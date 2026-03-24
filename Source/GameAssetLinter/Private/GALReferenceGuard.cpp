// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "GALReferenceGuard.h"
#include "GALSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Async/Async.h"
#include "Editor.h"
#include "Misc/CoreDelegates.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Misc/OutputDevice.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"
#include "UObject/SoftObjectPtr.h"
#include "Widgets/Notifications/SNotificationList.h"

DEFINE_LOG_CATEGORY_STATIC(LogGALRefGuard, Log, All);

namespace GALReferenceGuardInternal
{
	static FGALReferenceGuard* GInstance = nullptr;
}

// ---------------------------------------------------------------------------
// FGALAssetReferenceFilter
// ---------------------------------------------------------------------------

FGALAssetReferenceFilter::FGALAssetReferenceFilter(TArray<FString>&& InReferencerPackagePaths)
	: ReferencerPackagePaths(MoveTemp(InReferencerPackagePaths))
{
}

bool FGALAssetReferenceFilter::PassesFilter(const FAssetData& AssetData, FText* OutOptionalFailureReason) const
{
	if (!AssetData.IsValid())
	{
		return true;
	}

	const FString TargetPackagePath = AssetData.PackageName.ToString();
	if (TargetPackagePath.IsEmpty())
	{
		return true;
	}

	for (const FString& SourcePath : ReferencerPackagePaths)
	{
		if (FGALReferenceGuard::IsViolationStatic(SourcePath, TargetPackagePath))
		{
			if (OutOptionalFailureReason)
			{
				*OutOptionalFailureReason = FText::Format(
					NSLOCTEXT("GameAssetLinter", "RefFilterBlocked",
						"Reference blocked by Game Asset Linter.\nReferencer: {0}\nTarget: {1}"),
					FText::FromString(SourcePath),
					FText::FromString(TargetPackagePath));
			}
			return false;
		}
	}

	return true;
}

// ---------------------------------------------------------------------------
// FGALReferenceGuard - helpers
// ---------------------------------------------------------------------------

void FGALReferenceGuard::ShowGuardNotification(const FText& Message, bool bSuccessIcon)
{
	UE_LOG(LogGALRefGuard, Warning, TEXT("%s"), *Message.ToString());

	const auto PostNotify = [Message, bSuccessIcon]()
	{
		if (!FSlateApplication::IsInitialized())
		{
			return;
		}
		FNotificationInfo Info(Message);
		Info.bFireAndForget = true;
		Info.ExpireDuration = 5.0f;
		Info.bUseSuccessFailIcons = true;
		TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info);
		if (Item.IsValid())
		{
			Item->SetCompletionState(bSuccessIcon ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
		}
	};

	if (IsInGameThread())
	{
		PostNotify();
	}
	else
	{
		AsyncTask(ENamedThreads::GameThread, PostNotify);
	}
}

bool FGALReferenceGuard::ShouldIgnoreReferencerPackage(const FString& SourcePackagePath)
{
	const UGALSettings* Settings = UGALSettings::Get();
	if (!Settings)
	{
		return true;
	}
	for (const FDirectoryPath& Dir : Settings->GuardIgnorePaths)
	{
		if (!Dir.Path.IsEmpty() && SourcePackagePath.StartsWith(Dir.Path, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

static FString NormalizeDirPath(const FString& InPath)
{
	FString Out = InPath;
	while (Out.Len() > 1 && Out[Out.Len() - 1] == TEXT('/'))
	{
		Out.LeftChopInline(1);
	}
	return Out;
}

static bool PathIsUnderDir(const FString& PackagePath, const FString& NormalizedDir)
{
	if (NormalizedDir.IsEmpty())
	{
		return false;
	}
	if (!PackagePath.StartsWith(NormalizedDir, ESearchCase::IgnoreCase))
	{
		return false;
	}
	if (PackagePath.Len() == NormalizedDir.Len())
	{
		return true;
	}
	return PackagePath[NormalizedDir.Len()] == TEXT('/');
}

bool FGALReferenceGuard::IsViolationStatic(const FString& SourcePackagePath, const FString& TargetPackagePath)
{
	if (SourcePackagePath.IsEmpty() || TargetPackagePath.IsEmpty())
	{
		return false;
	}
	if (SourcePackagePath.Equals(TargetPackagePath, ESearchCase::IgnoreCase))
	{
		return false;
	}

	// Only apply domain rules to /Game/ content targets; engine, script, and plugin
	// packages are always allowed as reference targets.
	if (!TargetPackagePath.StartsWith(TEXT("/Game/"), ESearchCase::IgnoreCase))
	{
		return false;
	}

	if (ShouldIgnoreReferencerPackage(SourcePackagePath))
	{
		return false;
	}

	const UGALSettings* Settings = UGALSettings::Get();
	if (!Settings || !Settings->bEnableReferenceGuard)
	{
		return false;
	}

	for (const FGALReferenceDomainRule& Rule : Settings->ReferenceDomainRules)
	{
		if (!Rule.bEnabled || Rule.RootPath.Path.IsEmpty())
		{
			continue;
		}

		const FString NormRoot = NormalizeDirPath(Rule.RootPath.Path);

		if (!PathIsUnderDir(SourcePackagePath, NormRoot))
		{
			continue;
		}

		// Source is under this Root — Target must be under Root itself or in the whitelist.
		if (PathIsUnderDir(TargetPackagePath, NormRoot))
		{
			continue;
		}

		bool bAllowed = false;
		for (const FDirectoryPath& AllowedPath : Rule.CanRefPaths)
		{
			if (!AllowedPath.Path.IsEmpty()
				&& PathIsUnderDir(TargetPackagePath, NormalizeDirPath(AllowedPath.Path)))
			{
				bAllowed = true;
				break;
			}
		}

		if (!bAllowed)
		{
			UE_LOG(LogGALRefGuard, Warning,
				TEXT("Reference BLOCKED: [%s] -> [%s] (rule root: %s)"),
				*SourcePackagePath, *TargetPackagePath, *NormRoot);
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// FGALReferenceGuard - lifecycle
// ---------------------------------------------------------------------------

FGALReferenceGuard::FGALReferenceGuard()
{
}

FGALReferenceGuard::~FGALReferenceGuard()
{
	Unregister();
}

void FGALReferenceGuard::Register()
{
	if (GALReferenceGuardInternal::GInstance)
	{
		return;
	}
	GALReferenceGuardInternal::GInstance = this;

	// GEditor is NULL during StartupModule; defer the filter binding until the engine is ready.
	if (GEditor)
	{
		GEditor->OnMakeAssetReferenceFilter().BindRaw(this, &FGALReferenceGuard::MakeFilter);
	}
	else
	{
		PostEngineInitHandle = FCoreDelegates::OnPostEngineInit.AddRaw(this, &FGALReferenceGuard::OnPostEngineInit);
	}

	PreviousIsPackageOKToSave = FCoreUObjectDelegates::IsPackageOKToSaveDelegate;
	FCoreUObjectDelegates::IsPackageOKToSaveDelegate.BindStatic(&FGALReferenceGuard::IsPackageOKToSaveChained);
}

void FGALReferenceGuard::OnPostEngineInit()
{
	if (PostEngineInitHandle.IsValid())
	{
		FCoreDelegates::OnPostEngineInit.Remove(PostEngineInitHandle);
		PostEngineInitHandle.Reset();
	}

	if (GEditor)
	{
		GEditor->OnMakeAssetReferenceFilter().BindRaw(this, &FGALReferenceGuard::MakeFilter);
		UE_LOG(LogGALRefGuard, Log, TEXT("IAssetReferenceFilter bound to GEditor (deferred)."));
	}
}

void FGALReferenceGuard::Unregister()
{
	if (GALReferenceGuardInternal::GInstance != this)
	{
		return;
	}

	if (PostEngineInitHandle.IsValid())
	{
		FCoreDelegates::OnPostEngineInit.Remove(PostEngineInitHandle);
		PostEngineInitHandle.Reset();
	}

	if (GEditor)
	{
		GEditor->OnMakeAssetReferenceFilter().Unbind();
	}

	FCoreUObjectDelegates::IsPackageOKToSaveDelegate = PreviousIsPackageOKToSave;
	PreviousIsPackageOKToSave.Unbind();

	GALReferenceGuardInternal::GInstance = nullptr;
}

// ---------------------------------------------------------------------------
// IAssetReferenceFilter factory — called by the engine every time an asset
// picker opens or a drag-drop into a property slot is evaluated.
// ---------------------------------------------------------------------------

TSharedPtr<IAssetReferenceFilter> FGALReferenceGuard::MakeFilter(const FAssetReferenceFilterContext& Context)
{
	const UGALSettings* Settings = UGALSettings::Get();
	if (!Settings || !Settings->bEnableReferenceGuard || Settings->ReferenceDomainRules.Num() == 0)
	{
		return nullptr;
	}

	TArray<FString> ReferencerPaths;
	for (const FAssetReferenceFilterReferencerInfo& Info : Context.GetReferencingAssets())
	{
		const FString PkgName = Info.Data.PackageName.ToString();
		if (!PkgName.IsEmpty())
		{
			ReferencerPaths.AddUnique(PkgName);
		}
	}

	if (ReferencerPaths.Num() == 0)
	{
		return nullptr;
	}

	UE_LOG(LogGALRefGuard, Verbose, TEXT("MakeFilter: creating filter for %d referencer(s)"), ReferencerPaths.Num());
	return MakeShared<FGALAssetReferenceFilter>(MoveTemp(ReferencerPaths));
}

// ---------------------------------------------------------------------------
// Save-time interception
// ---------------------------------------------------------------------------

bool FGALReferenceGuard::IsPackageOKToSaveChained(UPackage* Package, const FString& Filename, FOutputDevice* Error)
{
	FGALReferenceGuard* Self = GALReferenceGuardInternal::GInstance;
	if (Self)
	{
		if (!IsInGameThread())
		{
			if (Self->PreviousIsPackageOKToSave.IsBound())
			{
				return Self->PreviousIsPackageOKToSave.Execute(Package, Filename, Error);
			}
			return true;
		}
		if (!Self->IsPackageOKToSaveImpl(Package, Filename, Error))
		{
			return false;
		}
		if (Self->PreviousIsPackageOKToSave.IsBound())
		{
			return Self->PreviousIsPackageOKToSave.Execute(Package, Filename, Error);
		}
	}
	return true;
}

void FGALReferenceGuard::GatherReferencedPackageNames(UPackage* Package, TSet<FName>& OutPackageNames) const
{
	if (!IsInGameThread() || !Package)
	{
		return;
	}

	FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AR = ARM.Get();

	TArray<FName> ARDeps;
	if (AR.GetDependencies(Package->GetFName(), ARDeps, UE::AssetRegistry::EDependencyCategory::All))
	{
		for (const FName& Dep : ARDeps)
		{
			OutPackageNames.Add(Dep);
		}
	}

	ForEachObjectWithPackage(Package, [&OutPackageNames](UObject* Obj) -> bool {
		if (!IsValid(Obj))
		{
			return true;
		}
		for (TFieldIterator<FProperty> It(Obj->GetClass(), EFieldIteratorFlags::IncludeSuper); It; ++It)
		{
			FProperty* Prop = *It;
			if (FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(Prop))
			{
				UObject* Ref = ObjProp->GetObjectPropertyValue_InContainer(Obj);
				if (IsValid(Ref) && Ref->GetOutermost() && Ref->GetOutermost() != GetTransientPackage())
				{
					OutPackageNames.Add(Ref->GetOutermost()->GetFName());
				}
			}
			else if (FSoftObjectProperty* SoftProp = CastField<FSoftObjectProperty>(Prop))
			{
				const FSoftObjectPtr Ptr = SoftProp->GetPropertyValue_InContainer(Obj);
				const FSoftObjectPath P = Ptr.ToSoftObjectPath();
				const FString LongPkg = P.GetLongPackageName();
				if (!LongPkg.IsEmpty())
				{
					OutPackageNames.Add(FName(*LongPkg));
				}
			}
		}
		return true;
	}, true);
}

bool FGALReferenceGuard::IsPackageOKToSaveImpl(UPackage* Package, const FString& Filename, FOutputDevice* Error) const
{
	if (!IsInGameThread())
	{
		return true;
	}
	const UGALSettings* Settings = UGALSettings::Get();
	if (!Settings || !Settings->bEnableReferenceGuard || !Package)
	{
		return true;
	}

	const FString SourcePath = Package->GetName();
	if (SourcePath.StartsWith(TEXT("/Script/")) || Package == GetTransientPackage())
	{
		return true;
	}
	if (ShouldIgnoreReferencerPackage(SourcePath))
	{
		return true;
	}

	TSet<FName> Deps;
	GatherReferencedPackageNames(Package, Deps);

	for (const FName& Dep : Deps)
	{
		const FString TargetPath = Dep.ToString();
		if (IsViolationStatic(SourcePath, TargetPath))
		{
			const FText Msg = FText::Format(
				NSLOCTEXT("GameAssetLinter", "SaveBlockedRef",
					"Save blocked: package '{0}' references '{1}' which violates a path reference rule."),
				FText::FromString(SourcePath),
				FText::FromString(TargetPath));
			ShowGuardNotification(Msg, false);
			if (Error)
			{
				Error->Logf(ELogVerbosity::Warning, TEXT("%s"), *Msg.ToString());
			}
			return false;
		}
	}

	return true;
}

bool FGALReferenceGuard::IsPackageAllowedToSave(UPackage* Package) const
{
	return IsPackageOKToSaveImpl(Package, FString(), nullptr);
}

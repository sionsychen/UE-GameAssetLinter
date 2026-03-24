// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Editor/AssetReferenceFilter.h"
#include "UObject/UObjectGlobals.h"

class UPackage;
class UGALSettings;

/**
 * IAssetReferenceFilter implementation that rejects assets whose package path
 * violates the configured FromPath->ToPath block rules.
 * Created per-query by FGALReferenceGuard::MakeFilter.
 */
class GAMEASSETLINTER_API FGALAssetReferenceFilter : public IAssetReferenceFilter
{
public:
	explicit FGALAssetReferenceFilter(TArray<FString>&& InReferencerPackagePaths);
	virtual bool PassesFilter(const FAssetData& AssetData, FText* OutOptionalFailureReason = nullptr) const override;

private:
	TArray<FString> ReferencerPackagePaths;
};

/**
 * Registers editor delegates to block disallowed cross-folder references per UGALSettings.
 *
 * Primary interception: IAssetReferenceFilter via GEditor->OnMakeAssetReferenceFilter().
 *   The engine calls this BEFORE an asset is assigned to a property — forbidden assets
 *   cannot be selected in pickers and the engine shows a notification automatically.
 *
 * Secondary interception: IsPackageOKToSave blocks saving packages that have
 *   illegal outgoing references (catches programmatic or pre-existing violations).
 */
class GAMEASSETLINTER_API FGALReferenceGuard
{
public:
	FGALReferenceGuard();
	~FGALReferenceGuard();

	void Register();
	void Unregister();

	bool IsPackageAllowedToSave(UPackage* Package) const;

	static bool IsViolationStatic(const FString& SourcePackagePath, const FString& TargetPackagePath);

private:
	TSharedPtr<IAssetReferenceFilter> MakeFilter(const struct FAssetReferenceFilterContext& Context);

	static bool IsPackageOKToSaveChained(UPackage* Package, const FString& Filename, FOutputDevice* Error);
	bool IsPackageOKToSaveImpl(UPackage* Package, const FString& Filename, FOutputDevice* Error) const;

	void GatherReferencedPackageNames(UPackage* Package, TSet<FName>& OutPackageNames) const;

	void OnPostEngineInit();

	static bool ShouldIgnoreReferencerPackage(const FString& SourcePackagePath);
	static void ShowGuardNotification(const FText& Message, bool bSuccessIcon = false);

	FDelegateHandle PostEngineInitHandle;
	FCoreUObjectDelegates::FIsPackageOKToSaveDelegate PreviousIsPackageOKToSave;
};

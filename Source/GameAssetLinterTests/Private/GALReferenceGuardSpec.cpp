// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "Misc/AutomationTest.h"
#include "GALSettings.h"
#include "GALReferenceGuard.h"

#if WITH_AUTOMATION_TESTS

static FDirectoryPath MakeDirPath(const FString& Path)
{
	FDirectoryPath Dir;
	Dir.Path = Path;
	return Dir;
}

static FGALReferenceDomainRule MakeRule(const FString& Root, TArray<FString> CanRef, bool bEnabled = true)
{
	FGALReferenceDomainRule Rule;
	Rule.bEnabled = bEnabled;
	Rule.RootPath.Path = Root;
	for (const FString& P : CanRef)
	{
		Rule.CanRefPaths.Add(MakeDirPath(P));
	}
	return Rule;
}

BEGIN_DEFINE_SPEC(FGALReferenceGuardSpec, "GameAssetLinter.ReferenceGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	UGALSettings* Settings = nullptr;

	TArray<FGALReferenceDomainRule> SavedRules;
	TArray<FDirectoryPath> SavedIgnorePaths;
	bool bSavedEnabled = true;

END_DEFINE_SPEC(FGALReferenceGuardSpec)

void FGALReferenceGuardSpec::Define()
{
	BeforeEach([this]()
	{
		Settings = UGALSettings::Get();
		check(Settings);

		SavedRules = Settings->ReferenceDomainRules;
		SavedIgnorePaths = Settings->GuardIgnorePaths;
		bSavedEnabled = Settings->bEnableReferenceGuard;

		Settings->ReferenceDomainRules.Empty();
		Settings->GuardIgnorePaths.Empty();
		Settings->bEnableReferenceGuard = true;
	});

	AfterEach([this]()
	{
		Settings->ReferenceDomainRules = SavedRules;
		Settings->GuardIgnorePaths = SavedIgnorePaths;
		Settings->bEnableReferenceGuard = bSavedEnabled;
	});

	// -----------------------------------------------------------------------
	// Basic whitelist logic
	// -----------------------------------------------------------------------

	Describe("Basic whitelist logic", [this]()
	{
		BeforeEach([this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {TEXT("/Game/SharedLib"), TEXT("/Game/Core")}));
		});

		It("should allow same-domain reference (target under root)", [this]()
		{
			TestFalse(TEXT("Same domain"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/FeatureA/SubFolder/OtherBP")));
		});

		It("should allow reference to CanRef path", [this]()
		{
			TestFalse(TEXT("CanRef SharedLib"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/SharedLib/SomeAsset")));

			TestFalse(TEXT("CanRef Core"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/Core/BaseClass")));
		});

		It("should block reference outside root and CanRef", [this]()
		{
			TestTrue(TEXT("Blocked external ref"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/FeatureB/SomeAsset")));
		});

		It("should allow reference when source is not under any rule root", [this]()
		{
			TestFalse(TEXT("Unconstrained source"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Unrelated/MyBP"),
					TEXT("/Game/FeatureB/SomeAsset")));
		});
	});

	// -----------------------------------------------------------------------
	// Path boundary matching
	// -----------------------------------------------------------------------

	Describe("Path boundary matching", [this]()
	{
		BeforeEach([this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/Blueprint"), {TEXT("/Game/Shared")}));
		});

		It("should NOT match root prefix across directory boundary", [this]()
		{
			// Source "/Game/BlueprintUtils/X" should NOT be under root "/Game/Blueprint"
			TestFalse(TEXT("Source boundary mismatch"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/BlueprintUtils/MyBP"),
					TEXT("/Game/Anything/Asset")));
		});

		It("should match source in subdirectory of root", [this]()
		{
			TestTrue(TEXT("Source in subdirectory, blocked target"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Blueprint/Sub/Deep/Asset"),
					TEXT("/Game/Other/Asset")));
		});

		It("should NOT match CanRef prefix across directory boundary", [this]()
		{
			// Target "/Game/SharedExtra/X" should NOT be under CanRef "/Game/Shared"
			TestTrue(TEXT("CanRef boundary mismatch blocks"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Blueprint/MyBP"),
					TEXT("/Game/SharedExtra/Asset")));
		});

		It("should match target exactly at CanRef directory", [this]()
		{
			TestFalse(TEXT("Target in CanRef subdir"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Blueprint/MyBP"),
					TEXT("/Game/Shared/SubFolder/Asset")));
		});
	});

	// -----------------------------------------------------------------------
	// Path format normalization
	// -----------------------------------------------------------------------

	Describe("Path format normalization", [this]()
	{
		It("should handle trailing slash on RootPath", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA/"), {TEXT("/Game/Allowed")}));

			TestTrue(TEXT("Root with trailing slash blocks"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/Forbidden/Asset")));

			TestFalse(TEXT("Root with trailing slash allows CanRef"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/Allowed/Asset")));
		});

		It("should handle trailing slash on CanRefPath", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {TEXT("/Game/Allowed/")}));

			TestFalse(TEXT("CanRef with trailing slash allows"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/Allowed/Asset")));
		});

		It("should be case-insensitive", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {TEXT("/Game/Allowed")}));

			TestFalse(TEXT("Case insensitive CanRef"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/game/featurea/MyBP"),
					TEXT("/GAME/ALLOWED/Asset")));

			TestTrue(TEXT("Case insensitive block"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/game/featurea/MyBP"),
					TEXT("/GAME/FORBIDDEN/Asset")));
		});
	});

	// -----------------------------------------------------------------------
	// Engine / Script path exclusion
	// -----------------------------------------------------------------------

	Describe("Engine path exclusion", [this]()
	{
		BeforeEach([this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {}));
		});

		It("should allow /Script/ targets", [this]()
		{
			TestFalse(TEXT("/Script/ allowed"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Script/Engine/Actor")));
		});

		It("should allow /Engine/ targets", [this]()
		{
			TestFalse(TEXT("/Engine/ allowed"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Engine/BasicShapes/Cube")));
		});

		It("should allow plugin content targets", [this]()
		{
			TestFalse(TEXT("Plugin content allowed"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Paper2D/SpriteTexture")));
		});
	});

	// -----------------------------------------------------------------------
	// Configuration switches
	// -----------------------------------------------------------------------

	Describe("Configuration switches", [this]()
	{
		It("should skip all checks when bEnableReferenceGuard is false", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {}));
			Settings->bEnableReferenceGuard = false;

			TestFalse(TEXT("Guard disabled"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/External/Asset")));
		});

		It("should skip disabled rules", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {}, false));

			TestFalse(TEXT("Disabled rule skipped"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/External/Asset")));
		});

		It("should skip rules with empty RootPath", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT(""), {TEXT("/Game/Allowed")}));

			TestFalse(TEXT("Empty root skipped"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Something/MyBP"),
					TEXT("/Game/External/Asset")));
		});
	});

	// -----------------------------------------------------------------------
	// GuardIgnorePaths
	// -----------------------------------------------------------------------

	Describe("GuardIgnorePaths", [this]()
	{
		It("should skip check when source is in ignore list", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {}));
			Settings->GuardIgnorePaths.Add(MakeDirPath(TEXT("/Game/FeatureA")));

			TestFalse(TEXT("Ignored source"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/External/Asset")));
		});
	});

	// -----------------------------------------------------------------------
	// Edge cases
	// -----------------------------------------------------------------------

	Describe("Edge cases", [this]()
	{
		It("should return false for identical source and target", [this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {}));

			TestFalse(TEXT("Self-reference"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("/Game/FeatureA/MyBP")));
		});

		It("should return false for empty source", [this]()
		{
			TestFalse(TEXT("Empty source"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT(""),
					TEXT("/Game/Something/Asset")));
		});

		It("should return false for empty target", [this]()
		{
			TestFalse(TEXT("Empty target"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/MyBP"),
					TEXT("")));
		});

		It("should block when first rule allows but second rule blocks", [this]()
		{
			// Rule 1: Root=/Game/FeatureA, CanRef=/Game/Shared -> allows /Game/Shared
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {TEXT("/Game/Shared")}));
			// Rule 2: Root=/Game/FeatureA/Sub, CanRef=nothing -> blocks everything external
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA/Sub"), {}));

			// Source matches Rule 2 (more specific root), which has no CanRef -> blocked
			TestTrue(TEXT("Narrower rule blocks"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/FeatureA/Sub/MyBP"),
					TEXT("/Game/Shared/Asset")));
		});

		It("should allow when no rules are configured", [this]()
		{
			TestFalse(TEXT("No rules"),
				FGALReferenceGuard::IsViolationStatic(
					TEXT("/Game/Anything/MyBP"),
					TEXT("/Game/Other/Asset")));
		});
	});

	// -----------------------------------------------------------------------
	// FGALAssetReferenceFilter::PassesFilter
	// -----------------------------------------------------------------------

	Describe("FGALAssetReferenceFilter::PassesFilter", [this]()
	{
		BeforeEach([this]()
		{
			Settings->ReferenceDomainRules.Add(
				MakeRule(TEXT("/Game/FeatureA"), {TEXT("/Game/Allowed")}));
		});

		It("should pass filter for allowed target", [this]()
		{
			TArray<FString> Refs = {TEXT("/Game/FeatureA/MyBP")};
			FGALAssetReferenceFilter Filter(MoveTemp(Refs));

			FAssetData AllowedAsset;
			AllowedAsset.PackageName = FName(TEXT("/Game/Allowed/Texture"));
			AllowedAsset.AssetName = FName(TEXT("Texture"));

			FText Reason;
			TestTrue(TEXT("Allowed asset passes"), Filter.PassesFilter(AllowedAsset, &Reason));
		});

		It("should fail filter for blocked target with reason text", [this]()
		{
			TArray<FString> Refs = {TEXT("/Game/FeatureA/MyBP")};
			FGALAssetReferenceFilter Filter(MoveTemp(Refs));

			FAssetData BlockedAsset;
			BlockedAsset.PackageName = FName(TEXT("/Game/Forbidden/Texture"));
			BlockedAsset.AssetName = FName(TEXT("Texture"));

			FText Reason;
			TestFalse(TEXT("Blocked asset fails"), Filter.PassesFilter(BlockedAsset, &Reason));
			TestTrue(TEXT("Reason is not empty"), !Reason.IsEmpty());
		});

		It("should pass filter for invalid asset data", [this]()
		{
			TArray<FString> Refs = {TEXT("/Game/FeatureA/MyBP")};
			FGALAssetReferenceFilter Filter(MoveTemp(Refs));

			FAssetData InvalidAsset;
			TestTrue(TEXT("Invalid asset passes"), Filter.PassesFilter(InvalidAsset));
		});
	});
}

#endif // WITH_AUTOMATION_TESTS

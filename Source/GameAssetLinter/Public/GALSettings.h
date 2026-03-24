// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UObject/SoftObjectPath.h"
#include "GALSettings.generated.h"

/**
 * Whitelist rule: assets under RootPath can ONLY reference packages whose path
 * starts with one of the CanRefPaths entries (or RootPath itself).
 * Any other outgoing reference is blocked.
 */
USTRUCT(BlueprintType)
struct FGALReferenceDomainRule
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Rule")
	bool bEnabled = true;

	/** Root path prefix — assets under this folder are subject to this rule. */
	UPROPERTY(Config, EditAnywhere, Category = "Rule", meta = (LongPackageName))
	FDirectoryPath RootPath;

	/** Allowed reference targets (whitelist). Assets under RootPath may only reference
	 *  packages whose path starts with one of these prefixes, or RootPath itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Rule", meta = (LongPackageName))
	TArray<FDirectoryPath> CanRefPaths;
};

UCLASS(config = GAL, defaultconfig, meta = (DisplayName = "Game Asset Linter"))
class GAMEASSETLINTER_API UGALSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UGALSettings(const FObjectInitializer& ObjectInitializer);

	/** Master switch for path-based reference blocking. */
	UPROPERTY(Config, EditAnywhere, Category = "Reference Guard")
	bool bEnableReferenceGuard = true;

	/** Domain rules (whitelist model): each entry defines a Root path and the
	 *  list of paths that Root is allowed to reference. */
	UPROPERTY(Config, EditAnywhere, Category = "Reference Guard")
	TArray<FGALReferenceDomainRule> ReferenceDomainRules;

	/** Packages whose path starts with any of these are never checked (referencer side). */
	UPROPERTY(Config, EditAnywhere, Category = "Reference Guard", meta = (LongPackageName))
	TArray<FDirectoryPath> GuardIgnorePaths;

	static UGALSettings* Get();

	/** Opens Project Settings on this UDeveloperSettings section. */
	void OpenSettings() const;
};

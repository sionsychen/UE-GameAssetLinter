// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"

class FGALToolbar;
class FGALCommands;
class FGALReferenceGuard;

class FGameAssetLinterModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static inline FGameAssetLinterModule& Get()
	{
		return FModuleManager::LoadModuleChecked<FGameAssetLinterModule>("GameAssetLinter");
	}

	static inline bool IsAvailable()
	{
		return FModuleManager::Get().IsModuleLoaded("GameAssetLinter");
	}

private:
	TSharedPtr<FGALToolbar> Toolbar;
	TSharedPtr<FGALCommands> Commands;
	FGALReferenceGuard* ReferenceGuard = nullptr;
};

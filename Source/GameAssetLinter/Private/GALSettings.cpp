// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "GALSettings.h"
#include "ISettingsModule.h"
#include "Modules/ModuleManager.h"

UGALSettings::UGALSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

UGALSettings* UGALSettings::Get()
{
	return GetMutableDefault<UGALSettings>();
}

void UGALSettings::OpenSettings() const
{
	// UDeveloperSettings is registered automatically; only navigate to its section (avoid duplicate RegisterSettings).
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		const UGALSettings* Defaults = GetDefault<UGALSettings>();
		// UE 5.5+: UDeveloperSettings::GetCategoryName() returns FName (not FString).
		SettingsModule->ShowViewer(FName(TEXT("Project")), Defaults->GetCategoryName(), UGALSettings::StaticClass()->GetFName());
	}
}

// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"
#include "Styling/AppStyle.h"

class FGALCommands : public TCommands<FGALCommands>
{
public:
	FGALCommands()
		: TCommands<FGALCommands>(
			TEXT("GameAssetLinter"),
			NSLOCTEXT("Contexts", "GameAssetLinter", "Game Asset Linter"),
			NAME_None,
			FAppStyle::GetAppStyleSetName()
		)
	{}

	virtual void RegisterCommands() override;

	TSharedPtr<FUICommandInfo> OpenSettings;
};

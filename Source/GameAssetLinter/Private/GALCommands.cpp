// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "GALCommands.h"

#define LOCTEXT_NAMESPACE "GameAssetLinter"

void FGALCommands::RegisterCommands()
{
	UI_COMMAND(OpenSettings, "GAL Settings", "Open Game Asset Linter path reference settings", EUserInterfaceActionType::Button, FInputGesture());
}

#undef LOCTEXT_NAMESPACE

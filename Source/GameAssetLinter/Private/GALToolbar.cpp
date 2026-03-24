// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "GALToolbar.h"
#include "GALCommands.h"
#include "GALSettings.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"

#define LOCTEXT_NAMESPACE "GameAssetLinter"

FGALToolbar::FGALToolbar()
{}

FGALToolbar::~FGALToolbar()
{}

void FGALToolbar::Initialize()
{
	CommandList = MakeShareable(new FUICommandList);

	const FGALCommands& Commands = FGALCommands::Get();

	CommandList->MapAction(
		Commands.OpenSettings,
		FExecuteAction::CreateRaw(this, &FGALToolbar::OnOpenSettings),
		FCanExecuteAction());

	AddToolbarExtension();
}

void FGALToolbar::Shutdown()
{
	if (ToolbarExtender.IsValid())
	{
		FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");
		LevelEditorModule.GetToolBarExtensibilityManager()->RemoveExtender(ToolbarExtender);
		ToolbarExtender.Reset();
	}

	CommandList.Reset();
}

void FGALToolbar::AddToolbarExtension()
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");

	ToolbarExtender = MakeShareable(new FExtender);

	ToolbarExtender->AddToolBarExtension(
		"Content",
		EExtensionHook::After,
		CommandList,
		FToolBarExtensionDelegate::CreateRaw(this, &FGALToolbar::OnToolbarExtension));

	LevelEditorModule.GetToolBarExtensibilityManager()->AddExtender(ToolbarExtender);
}

void FGALToolbar::OnToolbarExtension(FToolBarBuilder& Builder)
{
	Builder.BeginSection("GameAssetLinter");
	{
		Builder.AddToolBarButton(
			FGALCommands::Get().OpenSettings,
			NAME_None,
			LOCTEXT("OpenSettings", "GAL Settings"),
			LOCTEXT("OpenSettings_Tooltip", "Open Game Asset Linter path reference settings"),
			FSlateIcon());
	}
	Builder.EndSection();
}

void FGALToolbar::OnOpenSettings()
{
	UGALSettings::Get()->OpenSettings();
}

#undef LOCTEXT_NAMESPACE

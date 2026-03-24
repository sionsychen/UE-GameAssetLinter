// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "GameAssetLinter.h"
#include "GALSettings.h"
#include "GALCommands.h"
#include "GALToolbar.h"
#include "GALReferenceGuard.h"

#define LOCTEXT_NAMESPACE "FGameAssetLinterModule"

void FGameAssetLinterModule::StartupModule()
{
	UE_LOG(LogTemp, Log, TEXT("GameAssetLinter module started (path reference guard)."));

	Commands = MakeShareable(new FGALCommands);
	Commands->Register();

	Toolbar = MakeShareable(new FGALToolbar);
	Toolbar->Initialize();

	ReferenceGuard = new FGALReferenceGuard();
	ReferenceGuard->Register();
}

void FGameAssetLinterModule::ShutdownModule()
{
	if (ReferenceGuard)
	{
		ReferenceGuard->Unregister();
		delete ReferenceGuard;
		ReferenceGuard = nullptr;
	}

	if (Toolbar.IsValid())
	{
		Toolbar->Shutdown();
		Toolbar.Reset();
	}

	if (Commands.IsValid())
	{
		Commands->Unregister();
		Commands.Reset();
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FGameAssetLinterModule, GameAssetLinter)

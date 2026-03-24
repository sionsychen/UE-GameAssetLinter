// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

class FToolBarBuilder;

class FGALToolbar : public TSharedFromThis<FGALToolbar>
{
public:
	FGALToolbar();
	~FGALToolbar();

	void Initialize();
	void Shutdown();

private:
	void AddToolbarExtension();
	void OnToolbarExtension(FToolBarBuilder& Builder);
	void OnOpenSettings();

	TSharedPtr<class FExtender> ToolbarExtender;
	TSharedPtr<class FUICommandList> CommandList;
};

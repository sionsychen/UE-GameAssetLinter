// Copyright (c) 2026 sion.sychen. Licensed under the MIT License.

#include "Modules/ModuleManager.h"

class FGameAssetLinterTestsModule : public IModuleInterface
{
public:
	virtual void StartupModule() override {}
	virtual void ShutdownModule() override {}
};

IMPLEMENT_MODULE(FGameAssetLinterTestsModule, GameAssetLinterTests)

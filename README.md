# GameAssetLinter

Unreal Engine editor plugin that **enforces asset reference rules between content folders** using a whitelist model. Prevent unwanted cross-module dependencies at the content level.

## How It Works

Define **domain rules** in Project Settings. Each rule specifies a **Root** folder and a list of **allowed reference targets** (CanRef). Assets under the Root path can only reference:

- Other assets under the same Root (same-domain references)
- Assets under any path in the CanRef list

Any other outgoing reference is **blocked**. Assets not covered by any rule are unconstrained.

```
Rule:
  Root:    /Game/FeatureA
  CanRef:  /Game/SharedLib, /Game/Core

Result:
  /Game/FeatureA/MyBP  ->  /Game/FeatureA/Sub/Other    OK  (same domain)
  /Game/FeatureA/MyBP  ->  /Game/SharedLib/Texture      OK  (in CanRef)
  /Game/FeatureA/MyBP  ->  /Game/Core/BaseClass         OK  (in CanRef)
  /Game/FeatureA/MyBP  ->  /Game/FeatureB/SomeAsset     BLOCKED
```

Engine, script, and plugin content paths (`/Script/`, `/Engine/`, etc.) are always allowed as reference targets.

## Interception Points

- **Asset picker filtering** — forbidden assets are filtered out in property editors via `IAssetReferenceFilter` (bound to `GEditor->OnMakeAssetReferenceFilter`)
- **Save-time validation** — packages with illegal outgoing references are blocked from saving, with a Slate notification

## Installation

Clone or download this repository into your project's `Plugins/` directory:

```
YourProject/
  Plugins/
    GameAssetLinter/    <-- this repo
      GameAssetLinter.uplugin
      Source/
      ...
```

Rebuild your project. The plugin is Editor-only and will not affect packaged builds.

## Configuration

Open **Edit > Project Settings**, then search for **Game Asset Linter** (under the Engine category).

| Setting | Description |
|---------|-------------|
| `bEnableReferenceGuard` | Master switch for all reference blocking |
| `ReferenceDomainRules` | Array of whitelist rules, each with a Root path and CanRef list |
| `GuardIgnorePaths` | Packages under these prefixes are never checked as referencers |

Each `ReferenceDomainRule` has:

| Field | Description |
|-------|-------------|
| `bEnabled` | Enable/disable this individual rule |
| `RootPath` | Folder prefix whose assets are subject to this rule |
| `CanRefPaths` | Allowed reference target prefixes (whitelist) |

## Running Tests

The plugin includes an automated test suite (`GameAssetLinterTests` module) covering all `IsViolationStatic` branches.

**In-editor:**

Window > Developer Tools > Session Frontend > Automation tab, check `GameAssetLinter.ReferenceGuard`, then click Start.

**Command line (CI-friendly):**

```
UnrealEditor-Cmd.exe YourProject.uproject -ExecCmds="Automation RunTests GameAssetLinter.ReferenceGuard;Quit" -NullRHI -NoSound -Unattended
```

## Compatibility

- Unreal Engine 5.x (developed and tested against UE 5.5 / 5.6 APIs)
- Editor-only plugin (no runtime impact)

## License

[MIT](LICENSE)

# SimInput

Enhanced Input extensions for Unreal Engine 5: an auto-discovering local-player
input subsystem, a key-selector widget that can also capture **gamepad analog
inputs** (sticks/triggers), a user-settings base class, a ready-made key
remapping UI, and reusable control binders (axis plus slew, press, toggle, detents).

The dev host project targets **UE 5.8**. This repository is the development host
for the plugin; consumer projects only sync in [`Plugins/SimInput/`](Plugins/SimInput/)
(see [Installing into a consumer project](#installing-into-a-consumer-project)).

Renamed from **EnhancedInputTools** during the 2025-11 repo split.
[`Config/DefaultSimInput.ini`](Plugins/SimInput/Config/DefaultSimInput.ini) ships
CoreRedirects for the old plugin, module, and content names, so existing content
and saved user settings keep working after the rename.

## Features

### `UCustomInputSubsystem` — Enhanced Input local-player subsystem

- `GetAllIMCAssets` — scans the Asset Registry for every
  `UInputMappingContext` under `/Game` and loads them.
- `RegisterUserSettings` — registers every discovered mapping context with the
  Enhanced Input user settings profile so its mappings can be remapped and
  persisted.
- `GetPlayerMappableActionMappingsAndCategories` — returns the current (possibly
  remapped) player-mappable key rows for building a remapping UI.

### `UAdvancedInputKeySelector` — UMG widget

A fork of the engine's Input Key Selector with additions:

- Captures keyboard chords, mouse buttons, and gamepad buttons, like the stock
  widget.
- **Analog capture:** while listening, the widget tracks stick/trigger axes and
  selects the axis with the largest excursion past a ~0.3 threshold — the stock
  UMG widget cannot rebind axes at all. Gamepad axes follow `bAllowGamepadKeys`,
  and the current best guess is previewed on the button while you move the
  stick.
- **Escape keys:** an editable `EscapeKeys` array (defaults to
  `Gamepad_Special_Right`, the console "Menu" button) that cancel listen mode
  like Escape does.
- Clearing a binding: right mouse click, or Gamepad Face Button Left (A/Cross).

### `USimInputUserSettings` — user settings base class

Set it as your project's Enhanced Input user settings class and it becomes the
per-player profile. `DefaultContexts` lets you register a fixed set of mapping
contexts in addition to the ones the subsystem auto-discovers.

### Remapping UI (plugin content, Blueprint)

- `WBP_InputRemappingMenu`, `WBP_InputRemappingCategory`,
  `WBP_InputRemappingAction`, `WBP_InputRemappingSelector` — the settings
  screen widgets built on the classes above.
- `WBP_StandardButton` — styled button base used by the menu.
- `BPFL_InputFunctions` — Blueprint function library glue.
- `BP_InputRemap` — `InputModifier` Blueprint for remap behavior.

### Control helpers

Plain Enhanced Input binders. They do not know about aircraft or JSBSim.
`Connect` takes an `UEnhancedInputComponent` and a callback. SimAircraft keeps
thin `*ToJSBSimProperty` structs that write the callback value into a named
JSBSim property.

| Struct | Behavior |
| --- | --- |
| `FDualInputControlAxis` | An analog axis sets the value. A held signed action slews it across `MinValue`..`MaxValue` in `FullChangeDurationSec`. |
| `FPressInputControlAction` | `true` when the action starts, `false` when it completes. |
| `FToggleInputControlAction` | Fires once per press. Holding does not repeat; releasing arms the next press. |
| `FDualInputControlAxisWithDetents` | Axis input writes through. A signed action steps to the next detent and rearms on complete. |

```cpp
#include "Controls/DualInputControlAxis.h"

FDualInputControlAxis Throttle(ThrottleAxis, ThrottleSlew, 0.f, 1.f, 3.f);
Throttle.Connect(EnhancedInputComponent, [this](float Value)
{
    SetThrottle(Value);
});
```

`Connect` is C++ only (`TFunction`). The structs are `BlueprintType`, so their
ranges, detents, and action references can be edited on a component.

Saved assets that embedded `FDualInputControlAxis`, `FPressInputControlAction`,
or `FToggleInputControlAction` from SimAircraft redirect to these types. See
[`Config/DefaultSimInput.ini`](Plugins/SimInput/Config/DefaultSimInput.ini).

## Layout

- `Plugins/SimInput/` — the plugin. This folder is the distributable that
  consumer projects (SimFramework) sync in; keep it free of project- or
  machine-specific code and of tests.
- `Source/SimInputDev/` — dev host module. Automation tests live here
  (`Source/SimInputDev/Private/DevTest/`), never inside the plugin.

## Requirements

- Unreal Engine 5.8 (the dev host's engine association; the plugin uses the
  Enhanced Input and UMG APIs current as of 5.8).
- The `EnhancedInput` plugin — enabled automatically as a dependency of SimInput.

## Installing into a consumer project

1. Copy `Plugins/SimInput/` from this repository into
   `<YourProject>/Plugins/SimInput/`.
2. Enable the plugin (it is `EnabledByDefault`, but verify in
   Edit → Plugins → Input → SimInput).
3. Point your project at the user settings class — in
   Project Settings → Engine → Enhanced Input, or in `DefaultInput.ini`:

   ```ini
   [/Script/EnhancedInput.EnhancedInputDeveloperSettings]
   bEnableUserSettings=True
   UserSettingsClass=/Script/SimInput.SimInputUserSettings
   ```

4. Mark the mappings you want remappable as player-mappable (each mapping needs
   Player Mappable Key Settings) and keep their mapping contexts under `/Game`
   (see the first bullet under
   [Known limitations](#known-limitations) for why).
5. Register contexts once at startup — for example from your PlayerController:

   ```cpp
   #include "CustomInputSubsystem.h"

   void AMyPlayerController::BeginPlay()
   {
       Super::BeginPlay();

       if (ULocalPlayer* LP = GetLocalPlayer())
       {
           if (UCustomInputSubsystem* Sub = LP->GetSubsystem<UCustomInputSubsystem>())
           {
               Sub->RegisterUserSettings();
           }
       }
   }
   ```

6. Add `WBP_InputRemappingMenu` to your settings screen. Loading, applying, and
   saving the profile uses the standard Enhanced Input user settings API.

## API quick reference

| Class | Member | Notes |
| --- | --- | --- |
| `UCustomInputSubsystem` | `GetAllIMCAssets(OutIMCs, OutModuleNames)` | Blocking: loads every IMC found under `/Game`. |
| `UCustomInputSubsystem` | `RegisterUserSettings()` | Registers all discovered IMCs with the player's settings profile. |
| `UCustomInputSubsystem` | `GetPlayerMappableActionMappingsAndCategories(OutRows)` | Current key rows for the remap UI. |
| `UAdvancedInputKeySelector` | `SelectedKey`, `OnKeySelected`, `OnIsSelectingKeyChanged` | Same shape as the stock Input Key Selector. |
| `UAdvancedInputKeySelector` | `EscapeKeys`, `SetEscapeKeys` | Keys that cancel listen mode (default: `Gamepad_Special_Right`). |
| `UAdvancedInputKeySelector` | `bAllowModifierKeys`, `bAllowGamepadKeys` | Chord and gamepad filtering (applies to buttons and analog capture). |
| `IInputUserPawnInterface` | `GetInputMappingContexts` / `GetInputMappingContextsPure` | Let a pawn advertise its mapping contexts. |
| `USimInputUserSettings` | `DefaultContexts`, `RegisterDefaultContexts()` | Fixed set of contexts registered in addition to auto-discovery. Null entries are skipped. |
| `FDualInputControlAxis` | `Connect` / `Disconnect` | Axis sets the value; a held action slews it. Callback is `void(float)`. |
| `FPressInputControlAction` | `Connect` / `Disconnect` | Press and release. Callback is `void(bool)`. |
| `FToggleInputControlAction` | `Connect` / `Disconnect` | One callback per press. |
| `FDualInputControlAxisWithDetents` | `Connect` / `Disconnect` | Axis writes through; the action steps `Detents`. |

## Building the dev host

Open `SimInputDev.uproject` in the editor, or build from the command line
(replace `UE_ROOT` with your engine install):

```bat
set UE_ROOT=E:\Unreal\UE_5.8
"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" SimInputDevEditor Win64 Development ^
  -project="%CD%\SimInputDev.uproject" -WaitMutex
```

`SimInputDev.Agent.uproject` is the same project with the engine's
MCP/editor toolset plugins enabled — open that one when driving the editor
through agent tooling; the plain `.uproject` is what CI and contributors
should use.

## Running tests

- **In editor:** Tools → Test Automation, filter for `SimInput`, run.
- **Headless** (replace `%UE_ROOT%` as above):

  ```bat
  "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\SimInputDev.uproject" ^
    -unattended -nopause -nullrhi ^
    -ExecCmds="Automation RunTests SimInput" ^
    -TestExit="Automation Test Queue Empty" -log
  ```

`SimInput.Smoke` loads the plugin widgets and Blueprint assets. The other
`SimInput.*` tests cover mapping-context discovery, user settings, the pawn
interface, key capture (keyboard, chord, mouse, gamepad, analog), a
profile save/load round trip, and the control helpers (axis clamp, slew, press,
toggle, and detent steps).

Press Play in the editor to open the dev remap harness on the Entry map. It
lists capture rows for each input kind, apply rows for Jump, Throttle, and
Look, live control-helper values, and the shipped `WBP_InputRemappingMenu`.
The helper rows read keys that are not used by the default pawn:

| Row | Keys |
| --- | --- |
| Dual axis | `I` / `K` set the value. Hold `U` / `J` to slew across -1..1 in 2 seconds. |
| Press | Hold `P`. |
| Toggle | Tap `T`. |
| Detents | `V` sets 1 and `B` sets 0. `F` / `G` step through 0, 0.25, 0.5, 0.75, 1. |

## Known limitations

These are the ones most likely to bite — the full list with file/line references
and suggested fixes is in [docs/CODE_REVIEW.md](docs/CODE_REVIEW.md), and planned
work is tracked in [docs/ROADMAP.md](docs/ROADMAP.md).

- IMC discovery scans `/Game` only. Mapping contexts inside plugin content
  folders are not found; register those via `DefaultContexts`.
- `GetAllIMCAssets` synchronously loads every discovered IMC — a large project
  will hitch when the remap UI opens. Reworking discovery is tracked in
  [docs/ROADMAP.md](docs/ROADMAP.md).
- There is no keyboard binding-clear gesture: right mouse click or Gamepad A
  clear a binding; pressing Enter (stock engine behavior) does not. This is
  deliberate — Enter stays free for UI navigation — but easy to change in
  `SAdvancedInputKeySelector::OnKeyDown` if you prefer the stock behavior.

## License

Distributed under the MIT License — see [LICENSE](LICENSE).

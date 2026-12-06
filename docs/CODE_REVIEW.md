# SimInput code review — dumb, dangerous, and different things

- **Reviewed:** commit `ced8039` ("Fix dev host: plugin-vs-module names in uproject, Private/DevTest layout, working headless runner"), main branch, 2026-12-05.
- **Scope:** all C++ in `Plugins/SimInput/Source/`, the dev host, plugin
  metadata, config, and repo hygiene. Content assets (`.uasset`) were checked
  for module references only; the Blueprint graphs themselves are binary and
  were not audited.
- **Method:** static review against the UE 5.8 Enhanced Input / UMG APIs. No
  build was run in the review environment, so "does not compile" claims are
  avoided; behavioral claims are reasoned from the source.
- **Baseline for "different":** the stock engine widgets
  (`UInputKeySelector` / `SInputKeySelector`) and stock Enhanced Input behavior.

## TL;DR

| ID | Finding | Severity |
|----|---------|----------|
| D1 | `UserSettings` dereferenced without a null check in one function, null-checked in its sibling — crash path when the project hasn't configured a user settings class | Critical |
| D2 | `static TMap AxisMap` in the Slate selector — shared mutable state across all widget instances, never cleared when listen mode is cancelled | High |
| D3 | `IInputUserPawnInterface::GetInputMappingContexts` is a `BlueprintNativeEvent` with no default `_Implementation` — landmine for C++ consumers | High |
| D4 | Missing `SIMINPUT_API` on `UCustomInputSubsystem` and `UAdvancedInputKeySelector` — linker errors for C++ consumers | High |
| D5 | No LICENSE file — the repo is all-rights-reserved, contradicting its purpose | High |
| D6 | `GetAllIMCAssets` synchronously loads every IMC under `/Game`, every call | Medium |
| D7 | `RegisterUserSettings` registers *every* IMC in the project, wanted or not | Medium |
| D8 | Include of an engine-private header (`Styling/DefaultStyleCache.h`) | Medium |
| M1–M9 | Smaller bugs and sloppiness, see "Dumb" | Low–Medium |
| F1–F6 | Deliberate deltas from stock UMG behavior, see "Different" | — |

The plugin's actual feature set (analog rebinding, escape keys, auto-discovery,
CoreRedirects on the rename, tests kept out of the distributable) is good. The
problems below are mostly about hardening the edges that consumers hit first.

---

## Dangerous

### D1 — Crash: unchecked `UserSettings` dereference (Critical)

`CustomInputSubsystem.cpp:36`:

```cpp
auto settings = Mapping.GetPlayerMappableKeySettings();
if (settings != nullptr)
{
    auto rowMappings = UserSettings->FindMappingsInRow(Mapping.GetMappingName()); // ← no null check
```

The sibling function `RegisterUserSettings()` (lines 60–64) checks
`UserSettings` and bails with an error log — so the author knows it can be null.
`UserSettings` is only populated when the project has configured an Enhanced
Input user settings class; a consumer who enables the plugin but skips that step
gets a guaranteed access violation the first time a Blueprint calls this
function. Both functions are `BlueprintCallable`, so this is a one-click editor
crash.

**Fix:**

```cpp
if (settings != nullptr && UserSettings)
{
    for (const FPlayerKeyMapping& Row : UserSettings->FindMappingsInRow(Mapping.GetMappingName()))
    {
        OutActionKeyMappings.AddUnique(Row);
    }
}
```

### D2 — `static TMap<FKey, FVector> AxisMap` in `OnAnalogValueChanged` (High)

`SAdvancedInputDisplayWidget.cpp:146`. A function-local `static` mutable map is
shared by **every instance** of the selector and survives between listen
sessions:

- Two selectors listening at once (a remap menu with multiple rows) read and
  write the same axis history.
- It is only cleared after a *successful* selection (line 180). The Escape path
  (lines 237–240) and `OnFocusLost` (lines 290–296) cancel listen mode **without
  clearing**, so stale min/max data from a cancelled session leaks into the next
  one. Because "spread" is computed as `max - min` over everything ever seen,
  stale history can win the best-axis comparison and bind the wrong axis, or
  freeze an axis' spread below the 0.3 threshold so it takes a *bigger* stick
  movement than expected to register.
- While listening, the on-widget text preview (lines 183–190) also shows the
  best axis from possibly-stale data.

**Fix:** make `AxisMap` a member and reset it whenever listen mode ends:

```cpp
// SAdvancedInputDisplayWidget.h — private:
TMap<FKey, FVector> AxisMap;   // X = current, Y = min, Z = max

// SAdvancedInputDisplayWidget.cpp:
void SAdvancedInputKeySelector::SetIsSelectingKey(bool bInIsSelectingKey)
{
    if (bIsSelectingKey != bInIsSelectingKey)
    {
        bIsSelectingKey = bInIsSelectingKey;
        if (!bIsSelectingKey)
        {
            AxisMap.Reset();   // kill stale analog history on every exit path
        }
        ...
```

### D3 — `BlueprintNativeEvent` with no default implementation (High)

`InputUserPawnInterface.h:26–30`:

```cpp
UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Input")
const TArray<UInputMappingContext*> GetInputMappingContexts() const;

virtual const TArray<UInputMappingContext*> GetInputMappingContextsPure() const = 0;
```

`GetInputMappingContexts` is a `BlueprintNativeEvent`, but the plugin never
defines `GetInputMappingContexts_Implementation`. That means:

- Every **C++** implementer *must* write their own `_Implementation` or inherit a
  declared-but-undefined virtual — the failure appears as a confusing
  unresolved-external in the **consumer's** module, not this one. Worst kind of
  bug: it ships fine and detonates downstream.
- A **Blueprint** implementer that does not override the event falls through to
  a native implementation that does not exist.

There is also an API smell: `GetInputMappingContextsPure` is a second, pure
virtual function doing the same job. Pick one contract.

**Fix** (default body, and drop or keep the Pure variant deliberately):

```cpp
// InputUserPawnInterface.cpp
TArray<UInputMappingContext*> IInputUserPawnInterface::GetInputMappingContexts_Implementation() const
{
    return {};
}
```

### D4 — Missing `SIMINPUT_API` on two public classes (High)

- `CustomInputSubsystem.h:8` — `class UCustomInputSubsystem : public UEnhancedInputLocalPlayerSubsystem`
- `AdvancedInputKeySelector.h:21` — `class UAdvancedInputKeySelector : public UWidget`

No export macro. `USimInputUserSettings` and `IInputUserPawnInterface` *do* have
`SIMINPUT_API`, so this is just an oversight. Blueprint-only consumers won't
notice (reflection thunks live inside the module), but any consumer C++ that
includes these headers and calls the functions gets `LNK2019` in modular editor
builds. The README explicitly advertises "consumer projects sync this in", so C++
consumers are the target audience.

**Fix:** `class SIMINPUT_API UCustomInputSubsystem ...` and
`class SIMINPUT_API UAdvancedInputKeySelector ...`.

### D5 — No LICENSE (High, legal)

A repo whose stated purpose is "consumer projects sync in `Plugins/SimInput/`"
with no license means all rights reserved by default — consumers technically
have no right to copy it. Add a LICENSE (MIT or Apache-2.0 are the usual choices
for UE plugins) before calling it a distributable.

### D6 — `GetAllIMCAssets` synchronously loads every IMC, every call (Medium)

`CustomInputSubsystem.cpp:113` — `Asset.GetAsset()` forces a **blocking load**
of every `UInputMappingContext` under `/Game`, on the game thread, and the scan
runs on every call: `RegisterUserSettings()` calls it, and
`GetPlayerMappableActionMappingsAndCategories()` calls it again (so a remap UI
rebuilding its rows re-scans and re-loads). On a real project with dozens of
IMCs, opening the remap menu hitches.

**Fix sketch:** cache the `FAssetData` list (soft references) once and load
asynchronously (`FStreamableManager`), or at minimum cache the resolved IMCs per
session and don't re-enter the asset registry per UI refresh. Also reset the
output arrays at the top of the function — see M2.

### D7 — `RegisterUserSettings` registers *everything* (Medium)

Whatever the asset registry finds under `/Game` gets registered into the
player's settings profile: dev/test/unused IMCs included. Consequences: the remap
UI lists every mapping in the project, and the saved profile accumulates rows
for contexts the player never uses (orphaned when those assets are deleted
later).

The plugin already contains the right tool for this — `USimInputUserSettings::DefaultContexts`
is an explicit allow-list. Prefer that (or a scan restricted to specific
directories) over a registry-wide sweep, or document clearly that auto-discovery
is opt-in per project layout.

### D8 — Include of an engine-private header (Medium)

`AdvancedInputKeySelector.cpp:10`:

```cpp
#include "Styling/DefaultStyleCache.h"
```

`DefaultStyleCache.h` lives in `SlateCore/Private/Styling/` (hence the
`UE::Slate::Private` namespace). This compiled from a source build because UBT
leaks engine modules' private include paths, but it is not a supported include
for third-party code: Epic can move, rename, or remove it in any engine hotfix,
and installed-engine setups may not expose it at all. The engine gets away with
it because UMG is an engine module; this plugin is not.

**Fix:** default to public style APIs:

```cpp
WidgetStyle = FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
TextStyle  = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
// inside the IsEditorWidget() branch, use FAppStyle::Get() instead
```

---

## Dumb

### M1 — `SupportsKeyboardFocus()` hardcodes `true` (Medium)

`SAdvancedInputDisplayWidget.h:131`. The `IsFocusable` slate argument is stored
(`bIsFocusable`, lines 18 and 197) and passed to the inner `SButton` (line 26),
but `SupportsKeyboardFocus` ignores it, so every selector steals keyboard focus
even when configured not to. Stock `SInputKeySelector` returns `bIsFocusable`.

**Fix:** `return bIsFocusable;`.

### M2 — `GetAllIMCAssets` never resets its outputs (Medium)

`CustomInputSubsystem.cpp:91` — unlike the caller at line 15
(`OutActionKeyMappings.Reset()`), `GetAllIMCAssets` does not clear `OutIMCs` /
`OutModuleNames`. A Blueprint caller reusing the same arrays across calls gets
duplicates. **Fix:** `OutIMCs.Reset(); OutModuleNames.Reset();` at the top.

### M3 — Dead code in the module-name extraction (Low)

`CustomInputSubsystem.cpp:104` restricts the filter to `/Game`, so the
`/Engine` branch (line 121) and the `/Plugins` branch (line 129) can never
execute — every module name is `"Project"`. Either scan all roots or delete the
dead branches. Also dead: the `IMCAssets.Num() != ModuleNames.Num()` guard in
`RegisterUserSettings` (line 52) can't fail — `GetAllIMCAssets` appends in
lockstep.

### M4 — Wrong comment on `EscapeKeys` + leftover cruft (Low)

- `AdvancedInputKeySelector.h:73–75` — the `EscapeKeys` property carries the
  copy-pasted comment "When true gamepad keys are allowed...", which describes
  `bAllowGamepadKeys` above it.
- `AdvancedInputKeySelector.h:17` — `class SInputKeySelector;` forward
  declaration is unused.
- `CustomInputSubsystem.cpp:29` — unused `bIsPlayerMappable` variable; line 59 —
  commented-out line should be deleted.
- The Slate pair is named `SAdvancedInputDisplayWidget.h/.cpp` but contains
  `SAdvancedInputKeySelector`. Rename the files to match the class.
- `AdvancedInputKeySelector.h:14` — a Public header includes a Private header
  (`Slate/SAdvancedInputDisplayWidget.h` lives under `Private/Slate/`). A
  forward declaration (`class SAdvancedInputKeySelector;`) is enough for the
  `TSharedPtr` member; move the include into the .cpp.

### M5 — Function name promises categories it doesn't return (Low)

`GetPlayerMappableActionMappingsAndCategories` (CustomInputSubsystem.h:14) has
no categories in its signature. Rename to `GetPlayerMappableActionKeyRows` or
actually return categories.

### M6 — `abs()` instead of `FMath::Abs()` (Low)

`SAdvancedInputDisplayWidget.cpp:168` — unqualified `abs` on a float only works
via the C runtime's `double` overload; UE style is `FMath::Abs`. Same file: the
commented-out debug logging and `ProgressBar` leftovers (lines 156, 160, 188)
should go or be behind a compile flag.

### M7 — Copyright headers (Low)

`SimInput.h/.cpp`, both `Build.cs`, both `Target.cs` say "Copyright Epic Games,
Inc." (template leftovers), while the hand-written files still carry "Fill out
your copyright notice in the Description page of Project Settings." For a public
distributable, put the real copyright/license header everywhere.

### M8 — `.gitignore` typo (Low)

Line 9: `*.-uproject.DotSettings.user` — the stray `-` means the pattern never
matches Rider's `*.uproject.DotSettings.user` files. Fix the pattern.

### M9 — `USimInputUserSettings` details (Low)

- `SimInputUserSettings.cpp:12–13` — `RegisterDefaultContexts` passes each entry
  to `RegisterInputMappingContext` without a null check; an unset slot in the
  array can check/crash at boot. Add `if (row) ...`.
- `DefaultContexts` is hard references (`TArray<UInputMappingContext*>`) on the
  CDO of a settings object, which forces all referenced IMCs to stay resident.
  `TArray<TSoftObjectPtr<UInputMappingContext>>` with a load-on-demand would be
  lighter.
- `RegisterDefaultContexts()` is not a `UFUNCTION` and nothing in the repo calls
  it — as shipped it's dead code. Either expose it to BP or call it from
  somewhere meaningful.

### M10 — Thin test coverage (Low)

`SimInputDevSmokeTests.cpp` asserts that one plugin content asset loads. Fine as
a smoke test, but the subsystem logic (IMC discovery, settings registration, the
selector's state machine) has zero coverage — which is exactly where D1–D3
live. A world-less `FAutomationTest` that spins a temp package with two IMCs
would have caught the null path.

---

## Different (deltas from stock, deliberate or worth documenting)

### F1 — Analog capture is the headline feature (good)

`OnAnalogValueChanged` (`SAdvancedInputDisplayWidget.cpp:140–193`) tracks each
axis' min/max excursion, picks the axis with the largest spread once it exceeds
0.3, and live-previews the current best guess in the button text. Stock UMG
cannot rebind analog axes at all. This is the reason the widget exists.

### F2 — Enter no longer clears a binding (decide + document)

Stock `SInputKeySelector::OnKeyDown` clears the chord on `EKeys::Enter` **or**
Gamepad Face Button Left. This fork (line 210) kept only the gamepad button, so
on keyboard there is no clear gesture at all — users on mouse/keyboard can only
clear with a right-click. If dropping Enter was deliberate (to keep Enter free
for UI navigation), document it; otherwise restore:

```cpp
if (SelectedKey.IsSet() && SelectedKey.Get().Key.IsValid() &&
    (InKeyEvent.GetKey() == EKeys::Enter ||
     (bAllowGamepadKeys && InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Left)))
```

### F3 — Analog path ignores `bAllowGamepadKeys` (bug-ish delta)

The key path gates gamepad keys behind `bAllowGamepadKeys` (lines 197, 233), but
`OnAnalogValueChanged` only checks `bIsSelectingKey` — analog capture works even
when gamepad keys are disallowed. Fix: `if (!bIsSelectingKey || !bAllowGamepadKeys) return FReply::Unhandled();`

### F4 — Escape keys list (good addition)

`EscapeKeys` (default `Gamepad_Special_Right`) gives console controllers a
"cancel" that matches stock Escape semantics. Stock has nothing like it.
Documented in the README now.

### F5 — Convention-over-configuration IMC discovery (document)

Stock Enhanced Input requires explicit registration of contexts with user
settings; SimInput discovers everything under `/Game` automatically. That's a
real convenience and a real trap (D6/D7). The README now documents the `/Game`
restriction and the `DefaultContexts` alternative.

### F6 — It's a full fork of a stock UMG widget (maintenance note)

`UAdvancedInputKeySelector`/`SAdvancedInputKeySelector` are near-verbatim copies
of the engine's `UInputKeySelector`/`SInputKeySelector` (including the 5.2
deprecated-property pattern with Getter/Setter metadata). That's a legitimate
approach — UMG's versions aren't built for extension — but every engine upgrade
means re-diffing against the upstream widget or the fork rots. Worth a note in
the contributor docs with the engine version the fork was taken from.

### F7 — CoreRedirects on the rename (good)

`DefaultSimInput.ini` ships package/class redirects from the
EnhancedInputTools era — the right way to do the 2025-11 rename. One nit: with
`MatchSubstring=true`, `OldName="/EnhancedInputTools"` would also match a
hypothetical `/EnhancedInputToolsExtra` package. Edge case; fine to leave, worth
knowing.

---

## Repo and docs hygiene (fixed in this update)

- The build command hardcoded the author's machine paths
  (`E:\Unreal\UE_5.8\...`, `E:\Unreal\Unreal Projects\SimInput\...`). Replaced
  with a `UE_ROOT` variable.
- The README pointed at `Tools/RunHeadlessTest.ps1 (SimCore)`, which does not
  exist in this repo — a fresh clone got a broken instruction. Replaced with a
  self-contained headless automation command.
- `.uplugin` had empty `DocsURL` / `SupportURL` / `CreatedByURL` — filled with
  the GitHub repo URLs.
- README previously had no install steps, no API reference, and no known
  limitations; now it does.
- No CI: a GitHub Actions workflow that builds the dev host and runs
  `SimInput.Smoke` would have caught D4-class issues on a clean checkout. Engine
  licensing means the runner needs a self-hosted Windows machine or a provisioned
  engine cache, so a starter workflow is sketched below:

```yaml
# .github/workflows/ci.yml (sketch — requires a runner with UE 5.8 installed)
name: build-and-test
on: [push, pull_request]
jobs:
  windows:
    runs-on: [self-hosted, windows, ue5.8]
    steps:
      - uses: actions/checkout@v4
      - name: Build
        run: '"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" SimInputDevEditor Win64 Development -project="%GITHUB_WORKSPACE%\SimInputDev.uproject" -WaitMutex'
        shell: cmd
      - name: Smoke test
        run: '"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%GITHUB_WORKSPACE%\SimInputDev.uproject" -unattended -nopause -nullrhi -ExecCmds="Automation RunTests SimInput" -TestExit="Automation Test Queue Empty" -log'
        shell: cmd
```

## Suggested fix order

1. D1, D2, M1, M2 — small diffs, real crashes/bugs.
2. D4, D3 — one-line + five-line changes that unblock C++ consumers.
3. D5 — add a LICENSE.
4. F3, F2 — decide the input UX deltas, then document or fix.
5. D6/D7/M3 — rework discovery (cache + scoping), the only structural change.
6. D8 and the M4/M6/M7/M8 cleanup in one "hygiene" commit.

## What's already good

- Repo split is done right: the distributable plugin folder contains no tests
  and no project-specific code, and the README states that contract explicitly.
- CoreRedirects shipped with the rename instead of leaving old assets behind.
- Escape keys and analog capture are genuine gaps in stock UMG, solved here.
- The dev-host pattern (tests live outside the plugin) is exactly how a plugin
  repo should be laid out.

---

# Second pass — 2026-12-06 (commit `7846f5b`)

- **Scope:** everything added since the first review — the four control
  helpers, the PIE remap harness, the automation suite — plus a re-check of
  every first-pass finding.
- **Outcome:** the fixable findings went into the `review-fixes` patch series
  (nine commits). The structural work is documented in
  [docs/ROADMAP.md](ROADMAP.md) instead, because it needs design decisions
  rather than mechanical fixes.

## New findings (and their resolution)

| ID | Finding | Resolution |
|----|---------|------------|
| N1 | The slew integrator (`FDualInputControlAxis`) never reset `LastActionTime` when the press ended, so the first tick of the *next* press applied the whole gap between presses as one step — a 5 s pause with a 2 s `FullChangeDurationSec` slammed the value into the clamp | **Fixed**: reset on `Completed`/`Canceled`, per-tick delta clamped to 0.25 s; regression test added |
| N2 | The control helpers are USTRUCTs that own input bindings and `Disconnect()` in their destructor — copying/moving one (e.g. growing a `UPROPERTY` array containing them) silently removes its bindings | **Deferred to ROADMAP R3/R4** (shared binding state or a binder component); the safe interim contract is "connect once, never copy after" |
| N3 | The analog live preview was dead code: the text block's `Text` is a bound attribute, which shadows `SetText` | **Fixed**: preview flows through `AnalogPreviewText` and the `GetSelectedKeyText` getter |
| N4 | `Press`/`Toggle`/`Detents` never handled `ETriggerEvent::Canceled` — cancellable triggers (hold released early, broken chords) left them stuck held / swallowed the next press | **Fixed**: `Canceled` bound alongside `Completed` (no automation possible — the injection API always completes actions; noted in the test) |
| N5 | Two characterization tests enshrined the D2/F3 bugs, including a "drain" driver that existed purely to work around the shared static map | **Fixed with the bugs**: tests inverted, drain driver deleted |
| N6 | `SimInputDev.uproject` committed the engine's MCP/agent toolset plugins, so the public dev host silently ran an MCP stack | **Fixed**: uproject split into plain + `SimInputDev.Agent.uproject` |
| N7 | `DefaultContexts` remains C++-only, call-site-less, and hard-referenced | **Deferred to ROADMAP** (soft refs + `Initialize` override + BP exposure) |
| N8 | `FDualInputControlAxisWithDetents.FinalValue` was editable although the first axis event overwrites it; dead `LastAxisValue` members; silent `Detents < 2` rewrite; duplicated private deps in `SimInput.Build.cs` | **Fixed** |

## First-pass findings — status after the fix series

| ID | Status |
|----|--------|
| D1 (`UserSettings` null deref) | Fixed before this pass (verified, tested) |
| D2 (shared `static AxisMap`) | **Fixed** — per-instance member, reset on every listen-mode exit |
| D3 (missing `_Implementation`) | **Fixed** — default implementation shipped; `GetInputMappingContextsPure` consolidation deferred (R5, breaking) |
| D4 (missing `SIMINPUT_API`) | Fixed before this pass (verified) |
| D5 (no LICENSE) | **Fixed** — MIT added; swap the file if another license is preferred |
| D6/D7 (blocking, unscoped discovery) | Open — deferred to ROADMAP feature 3 / R1 |
| D8 (engine-private `DefaultStyleCache.h`) | **Fixed** — `FUMGCoreStyle` / `FAppStyle` |
| M1 (focus hardcode) | **Fixed** — returns `bIsFocusable` |
| M2 (append semantics) | Kept as intended behavior — now asserted by `SimInput.Subsystem.GetAllAppends` and documented on the node |
| M3 (dead branches, unreachable guard) | **Fixed** |
| M4 (cruft: stale comment, unused fwd decl, private include from public header, commented-out line, unused local) | **Fixed** (the `SAdvancedInputDisplayWidget.*` file rename deliberately deferred — breaking include churn) |
| M5 (function name promises categories) | Open — deferred (breaking rename, ROADMAP) |
| M6 (`abs()`, commented debug code) | **Fixed** |
| M7 (template copyright headers) | **Fixed** — project headers + MIT |
| M8 (`.gitignore` typo) | **Fixed** |
| M9 (`RegisterDefaultContexts` details) | Null check fixed earlier; soft refs and auto-call deferred (N7) |
| M10 (test coverage) | Addressed earlier — the suite now covers subsystem, settings, pawn interface, key capture, and the helpers |
| F2 (Enter does not clear) | Documented as deliberate (Enter stays free for UI navigation) in the README |
| F3 (analog ignores `bAllowGamepadKeys`) | **Fixed** — gamepad analog keys follow the filter; harness row updated |
| F4–F7 | No action (headline features / already documented) |

## Testing the fix series

Apply the patch on top of `7846f5b`, build the dev host, and run
`Automation RunTests SimInput`. Compared to `main`, expect:

- `SimInput.ControlHelpers` — binding count is now 4; new "re-press after a
  gap" assertion.
- `SimInput.KeySelector.Analog` — the drain driver is gone; the stale-history
  and `bAllowGamepadKeys` assertions are inverted (they now assert the fixed
  behavior).
- `SimInput.PawnInterface.ReturnsContexts` — new default-implementation
  assertions via `ASimInputDevBarePawn`.
- Everything else unchanged.

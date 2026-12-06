# SimInput roadmap

Last updated 2026-12-06 after the second code-review pass
([docs/CODE_REVIEW.md](CODE_REVIEW.md)); the fixes from that pass live in the
review-fix patch series. Items below are ordered by expected value to consumer
projects, not by effort.

## Near term

### 1. Key-conflict detection in the remap UI

The biggest gap between this remap UI and a shipped game's. Today a captured
key silently displaces or duplicates another binding; users only find out in
gameplay.

- Add `UCustomInputSubsystem::FindMappingsForKey(FKey)` — scan the registered
  (and remapped) player-mappable rows for other mappings already using the key.
  The data is already reachable through
  `GetPlayerMappableActionMappingsAndCategories` / `FindMappingsInRow`.
- Surface it in `UAdvancedInputKeySelector` (or the row widget) as a
  "used by X" badge plus `OnKeyConflict` event when the captured key is taken.
- Offer the two standard resolutions: *unbind the other mapping* or *swap the
  two keys*.

### 2. Reset to default (per row and global)

The engine API already exists — `UEnhancedInputUserSettings::ResetAllPlayerKeysInRow`
resets one row and `UnmapPlayerKey` clears a slot — but nothing in the shipped
widgets exposes it.

- Add a small reset button per row and a "Reset all" button to
  `WBP_InputRemappingMenu`.
- The dev harness is the right place to prove the flow: reset a remapped Jump
  back to SpaceBar and assert the row refreshes.

### 3. Scoped, async IMC discovery

`GetAllIMCAssets` does a registry-wide `/Game` sweep and a blocking
`Asset.GetAsset()` load of every hit on every call (both public functions
re-enter it). Large projects hitch when the remap menu opens, and everything
found is registered into the player profile, wanted or not.

- Extract discovery into `FSimInputImcDiscovery`: a cached `FAssetData` list,
  an async load path via `FStreamableManager`, and an `OnDiscoveryComplete`
  delegate.
- Drive the search roots from config so projects can scope it
  (`+SearchPaths=/Game/Input`), making `DefaultContexts` the explicit path and
  auto-discovery opt-in.
- The subsystem keeps its BlueprintCallable API as a façade and gains an async
  flavor. Discovery becomes unit-testable without a local player.

### 4. Blueprint-facing control binder component

The control helpers are C++-only (`TFunction` callbacks), and as USTRUCTs that
own input bindings they are dangerous to copy or store in arrays after
`Connect` (see N2 in the review).

- Add `USimInputControlBinderComponent`: an `UActorComponent` exposing the four
  helpers as `UPROPERTY` config and `Connect`-style BlueprintCallable functions
  backed by dynamic multicast delegates (`FOnControlValueChanged(float)`,
  `FOnControlToggled()`, ...).
- The component owns the binding lifetime (disconnect in `EndPlay` /
  `OnUnregister`), which also fixes the copy-semantics hazard: the structs
  become plain data.
- Ship ready-made editor-configurable rows (throttle with slew, flap detents,
  gear toggle) so sim projects can bind without C++.

### 5. Analog capture polish

- Expose the selection threshold (`AnalogSelectionThreshold`, currently the
  hardcoded 0.3 spread) as an editable property on `UAdvancedInputKeySelector`.
- Optional per-axis dead-zone handling during capture so a drifting stick
  cannot poison the min/max history.
- Optionally show the live spread as a progress fill while listening (the old
  `ProgressBar` comment sketched this).

## Later

### 6. Second binding slot in the UI

The engine supports `EPlayerMappableKeySlot::First` and `Second`; the shipped
widgets only expose First. Add a second selector per row (and apply both slots
in the save/apply path).

### 7. Gamepad navigation for the shipped menu

The Blueprint menu is currently mouse-driven: no focus path, no analog-stick
navigation, no console-friendly clear/back affordances. Needs a focusable
chain, "press A to rebind / hold X to clear" handling, and the
`EscapeKeys`/Face-Button gestures already implemented in the selector.

### 8. Profile import/export

Serialize the `USimInputUserSettings` profile to a user-visible file next to
the save slot. Cheap to build on the existing `SaveGameToSlot` plumbing and
very useful for support ("send me your input profile").

### 9. Continuous integration

Even a build-only job on a self-hosted Windows runner with UE 5.8 installed
would have caught the D4-class issues (missing `SIMINPUT_API`) on a clean
checkout; a follow-up job can run the `SimInput.*` automation suite headless.
A starter workflow is sketched in [CODE_REVIEW.md](CODE_REVIEW.md).

## Deferred refactors

These are behavior-preserving cleanups that did not fit the fix patch. Each is
safe to do independently.

- **R1 — extract IMC discovery** from `UCustomInputSubsystem` (see feature 3;
  fixes D6/D7 from the first review).
- **R2 — extract the analog-capture tracker** (`FAnalogCaptureTracker` with
  `Push(Key, Value)`, `BestKey()`, `Spread()`) out of
  `SAdvancedInputKeySelector::OnAnalogValueChanged`. The Slate widget only
  routes events; the spread logic gets direct unit tests.
- **R3 — shared binding-scope helper** for the four control structs ("bind N
  handles, remove them all once") to remove the `Connect`/`Disconnect`
  boilerplate.
- **R4 — the binder component** (see feature 4) is also the N2 fix.
- **R5 — unify the pawn interface contract:** keep the `BlueprintNativeEvent`,
  drop `GetInputMappingContextsPure` now that a default `_Implementation`
  exists. Breaking for the dev pawn and the tests only; update both.
- **Rename `SAdvancedInputDisplayWidget.*` to `SAdvancedInputKeySelector.*`**
  to match the class it contains, and consider renaming
  `UCustomInputSubsystem` to `USimInputSubsystem` (ship
  `+ClassRedirects=(OldName="/Script/SimInput.CustomInputSubsystem",NewName="/Script/SimInput.SimInputSubsystem")`
  in `Config/DefaultSimInput.ini` like the EnhancedInputTools rename).
  Deliberately not done in the fix patch: both break consumer include paths
  and saved Blueprints mid-stream.
- **`GetPlayerMappableActionMappingsAndCategories`** still promises categories
  it does not return (first review M5); rename to
  `GetPlayerMappableActionKeyRows` in the same breaking-change window.
- **`USimInputUserSettings`:** make `DefaultContexts` soft references
  (`TSoftObjectPtr`) so listed contexts stay unloaded until needed, call
  `RegisterDefaultContexts` automatically from an `Initialize` override, and
  expose it to Blueprint (first review M9 / second review N7).

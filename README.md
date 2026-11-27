# SimInput dev repo

Dev repo for the SimInput plugin: Enhanced Input extensions (custom
input subsystem, advanced key selector, user settings, remapping UI).
Renamed from EnhancedInputTools during the 2025-11 repo split.

## Layout

- `Plugins/SimInput/` - the plugin. This folder is the distributable that
  consumer projects (SimFramework) sync in; keep it free of project- or
  machine-specific code and of tests.
- `Source/SimInputDev/` - dev host module. Automation tests live here
  (DevTest), never inside the plugin.

## Build & test

```bash
"E:\Unreal\UE_5.8\Engine\Build\BatchFiles\Build.bat" SimInputDevEditor Win64 Development \
  -project="E:\Unreal\Unreal Projects\SimInput\SimInputDev.uproject" -WaitMutex
```

Open the .uproject in the editor for interactive work; run automation
tests headless via `Tools/RunHeadlessTest.ps1` (SimCore) or the
editor's Automation tab.

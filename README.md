# Project Sentinal

Project Sentinal is an original single-player, real-time city-defense strategy/simulation game built with Unreal Engine 5.8 for Windows keyboard and mouse. The design source of truth is [`sentinal/prd.md`](sentinal/prd.md); architecture and phase notes live under [`sentinal/Docs/`](sentinal/Docs/).

## Clone and fetch LFS assets

Install Git-LFS before opening the project so Unreal binary assets are fetched as real files rather than pointer text.

```powershell
git lfs install
git clone <repo-url> sentinal
cd sentinal
git lfs pull
```

## Paths

The Unreal project lives one level below the repository root:

```text
D:/projexts/sentinal/
  sentinal/
    sentinal.uproject
```

The commands below assume Unreal Engine is installed at `C:/Program Files/Epic Games/UE_5.8`.

## Regenerate project files

Run this after adding/removing modules or C++ files:

```powershell
dotnet "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" `
  -Mode=GenerateProjectFiles -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -Game -Engine
```

## Build

Build the editor target for PIE/editor work:

```powershell
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" `
  sentinalEditor Win64 Development -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -WaitMutex
```

Build the game target:

```powershell
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" `
  sentinal Win64 Development -Project="D:/projexts/sentinal/sentinal/sentinal.uproject" -WaitMutex
```

## Known environment caveat

UnrealBuildTool compiles project `*ModuleRules.dll` assemblies during project generation and builds. On Windows machines with Smart App Control or another App-Control/WDAC policy in enforced mode, a brand-new checkout may need to live in a policy-allowed location, or the policy may need to run in audit mode, so UE-generated unsigned `*ModuleRules.dll` files can load. Keep Smart App Control enabled unless an administrator explicitly chooses a different policy.

## Run the editor

```powershell
& "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe" `
  "D:/projexts/sentinal/sentinal/sentinal.uproject"
```

## Run headless automation tests

```powershell
& "C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" `
  "D:/projexts/sentinal/sentinal/sentinal.uproject" `
  -ExecCmds="Automation RunTests Sentinal; Quit" -unattended -nopause -nullrhi -nosound -log `
  -ReportExportPath="D:/projexts/sentinal/sentinal/Saved/AutomationReports"
```

## Package a development Windows build

```powershell
& "C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/RunUAT.bat" `
  BuildCookRun -project="D:/projexts/sentinal/sentinal/sentinal.uproject" `
  -platform=Win64 -clientconfig=Development -cook -build -stage -package
```

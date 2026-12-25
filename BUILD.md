# Spellwright v0.1 — Build & Packaging Guide

## Dependencies (Minimal)
- **SKSE64** (matching your Skyrim SE 1.5.97 or AE 1.6.x version)
- **Address Library for SKSE Plugins** (All-in-One SE or AE)
- **SkyUI**

## Why Windows CI or Local Build Is Required
Our shared Linux box has `python3`, `git`, and `gh`, and **no MSVC / Windows SDK / PapyrusCompiler**. Because **CommonLibSSE-NG** links against Skyrim's MSVC C++ ABI and Address Library, `Spellwright.dll` must be compiled with MSVC on Windows.

We provide **two clean build paths**:

### Option A (Recommended — Zero Local Setup): GitHub Actions CI
1. Push `/workspace/spellwright/` to a GitHub repo.
2. `.github/workflows/build.yml` runs on `windows-latest` and automatically builds **both C++ and Papyrus**:
   - Compiles `Spellwright.dll` via MSVC + vcpkg + CommonLibSSE-NG.
   - Downloads **Caprica v0.3.0** (`Orvid/Caprica`) and sparse-clones Skyrim SE base, SKSE64, and SkyUI SDK headers (`MrOctopus/nl_online`: `sse/source`, `skse64/source`, `skyui/source`, plus `TESV_Papyrus_Flags.flg`).
   - Compiles all four `.psc` scripts (`SpellwrightNative.psc`, `SpellwrightMCM.psc`, `SpellwrightAltarScript.psc`, `SpellwrightQuickTestBook.psc`) into `Scripts/*.pex` and verifies every `.pex` exists.
   - Uploads a ready-to-install MO2/Vortex artifact **`Spellwright-v0.1.0-Win64.zip`** containing `SKSE/Plugins/Spellwright.dll`, `SKSE/Plugins/Spellwright/specs/*.json`, `Scripts/*.pex`, and `Source/Scripts/*.psc`.

> **CI header assumptions:** The workflow fetches public Skyrim SE, SKSE64, and SkyUI Papyrus headers from `https://github.com/MrOctopus/nl_online` (`sse/source`, `skse64/source`, `skyui/source`) and Caprica `v0.3.0` from `https://github.com/Orvid/Caprica`. If that mirror ever moves, point the sparse-checkout step to any repo providing vanilla Skyrim SE + SKSE64 + SkyUI `.psc` headers and `TESV_Papyrus_Flags.flg`.

### Option B (Local on Jesse's Windows PC): 1-Click Script
1. Ensure Visual Studio 2022 (C++ Desktop), CMake 3.24+, Ninja, and `VCPKG_ROOT` are installed.
2. Run:
   ```powershell
   .\scripts\build_windows.ps1
   ```
3. Compile `papyrus/Source/Scripts/*.psc` with Creation Kit's `PapyrusCompiler.exe` or Caprica if building locally instead of via GitHub Actions.

## Minimal ESL Plugin (`Spellwright.esp`)
- Run `scripts/BuildSpellwrightESP.pas` in **SSEEdit** to generate the ESL-flagged `Spellwright.esp` (`SpellwrightMCMQuest`, `SpellwrightAltar`, `SpellwrightQuickTestTome`).

## Runtime JSON Hot-Reload
The C++ plugin loads `Data/SKSE/Plugins/Spellwright/specs/balance_formulas.json` and `spell_effects.json` at runtime (`kDataLoaded` or via MCM **Reload JSON Specs**), so design/balance tweaks never require recompiling the DLL.

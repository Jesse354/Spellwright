# Spellwright, stage 1

A bare SKSE plugin that proves the toolchain on Skyrim 1.7.x. It changes nothing in the game. It only writes a log file.

## What you need

- Git for Windows
- A free GitHub account
- Skyrim 1.7.x, SKSE 2.3.1 or newer, and Address Library for SKSE Plugins v13 or newer

## Steps

1. Open `CMakeLists.txt` and change `PLUGIN_AUTHOR` to your name.
2. Open a Command Prompt in this folder and run `setup-repo.bat`. It creates the git repository and pins CommonLibSSE-NG v16.13.0 as a submodule.
3. Create an empty repository on GitHub (private is fine), then run the two commands the script prints at the end (`git remote add origin ...` and `git push -u origin main`).
4. On GitHub, open the repository's **Actions** tab. The **Build plugin** run starts on its own. The first run takes a while because it builds libraries; later runs reuse a cache.
5. When the run is green, open it and download the artifact **Spellwright-stage1**. Unzip it. It contains `SKSE/Plugins/Spellwright.dll`.
6. Copy the `SKSE` folder into your game's `Data` folder (or install it as a mod in your mod manager).
7. Start the game through `skse64_loader.exe`, reach the main menu, then quit.
8. Open `Documents\My Games\Skyrim Special Edition\SKSE\Spellwright.log`.

## What success looks like

The log should contain lines like these:

```
Spellwright stage 1 loaded.
Skyrim runtime version: 1.7.x.x
SKSE version: 0x........
Message listener registered. Waiting for kDataLoaded.
Skyrim finished loading data (kDataLoaded). Running data checks.
Data check: NNNN spell records are loaded.
Data check OK: found 'Flames' with 1 effect(s), casting type ..., delivery ....
Data check: player character singleton is available.
```

## If something fails

- **SKSE shows "must be recompiled for new address library"**: the plugin declaration is wrong for your SKSE build. Send me the SKSE log (`skse64.log`).
- **A popup says "Unsupported address library format: 5"**: the build used a CommonLib that is too old. Send me the output of the **Show the pinned CommonLib version** step in the GitHub run.
- **The GitHub run fails**: open the failed step and send me its text. The first run is the most likely place for a setup problem.
- **No log file at all**: check that `skse64_loader.exe` was used and that Address Library v13+ is installed.

## License and publishing

This plugin links CommonLibSSE-NG statically, and CommonLibSSE-NG is GPL-3.0-or-later. The project is therefore licensed GPL-3.0-or-later (`LICENSE`). Third-party libraries are listed in `THIRD-PARTY-NOTICES.txt`.

Before publishing on Nexus:

- Keep the GitHub repository public, or otherwise make the full plugin source available, and link it on the mod page.
- Ship the `LICENSE` file and `THIRD-PARTY-NOTICES.txt` with the download.
- The GPL covers the plugin's code. Your ESP, book model use, and any art you make yourself are separate; choose the permissions you want for them on the Nexus page.

This is general information, not legal advice.

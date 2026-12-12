# Spellwright, stage 2

Stage 2 adds the slot pool and one hard-coded test spell that survives save, quit, and reload. There is no journal screen yet.

## Add the new files to the build

The zip holds new and changed files under `src/`. Unzip it over the project folder, then make one edit by hand so your `PLUGIN_AUTHOR` stays as it is.

In `CMakeLists.txt`, find:

```
	SOURCES
		src/main.cpp
```

and change it to:

```
	SOURCES
		src/main.cpp
		src/Persistence.cpp
		src/Slots.cpp
```

Then commit and push:

```
git add -A
git commit -m "Stage 2: slot pool, test spell, co-save"
git push
```

## Install

1. Download the new build from the Actions tab (the artifact is still called Spellwright-stage1). Copy `SKSE/Plugins/Spellwright.dll` into `Data/SKSE/Plugins`, replacing the old one.
2. Make sure `Spellwright.esp` (the cleaned copy) is in `Data` and ticked on in your mod list.
3. Launch with `skse64_loader.exe`.

## Test

1. **Load an existing save.** Do not start a new game. The test spell is created when a save loads.
2. A message appears at the top left: "Spellwright: test spell created."
3. Open the Magic menu. Find **Spellwright Test Spell** (probably under Destruction). Check that its cost shows 100 and that it lists two effects, fire and frost, if the build found a second spell that fits.
4. Equip it and cast it once. It is a concentration spell.
5. Save the game, quit to the desktop, start the game again, and load that save.
6. This time there should be **no** "test spell created" message. The spell must still be in the Magic menu and must still cast.

## What the log should show

First load:

```
Spellwright stage 2 loaded.
...
Slot pool OK: found all 128 slots in Spellwright.esp.
A save finished loading (kPostLoadGame).
Post-load: no recipes found, creating the test spell.
Slot 0 built: 'Spellwright Test Spell', ... effect(s), cost 100, casting type 2, delivery 2.
Post-load: gave the player 'Spellwright Test Spell' (slot 0).
Save: wrote 1 recipe(s).
```

After quitting and loading again:

```
Load: read 1 recipe(s) from the save.
Slot 0 built: 'Spellwright Test Spell', ...
Load: 1 recipe(s) rebuilt.
```

## Send me

- `Spellwright.log` after both tests.
- Anything odd you noticed in the Magic menu (wrong name, wrong cost, missing effects, a crash on load).
- If the second source was not found, the log line "Test spell: ..." tells me which spell it used.

# Spellwright, stage 3a

Stage 3a replaces the stage 2 test. The crafting engine now works with effects instead of source spells, as in the updated design: a target, a focus, and up to three effects with their own magnitude, duration and area. Four hard-coded test spells prove it. This build includes everything from stage 2, so you can skip the stage 2 test and test this one instead.

## Update (build 2)

Fixes after your first test: spells were priced at 0 (the rebuilt effects had no price), the hostile count was wrong, and Test 3 picked Ancano's weak Sparks. The four test spells are now rebuilt on every load, so just load your save; no new game is needed. They are removed and re-added each time, which is normal at this stage.

## Build

1. Unzip over your project folder. The file list is the same as stage 2, so if your `CMakeLists.txt` already lists `src/main.cpp`, `src/Persistence.cpp` and `src/Slots.cpp`, there is nothing to edit. If it does not, add the last two (see `STAGE2.md`).
2. Commit and push:

```
git add -A
git commit -m "Stage 3a: effect-based crafting engine and test spells"
git push
```

3. Download the artifact when the run is green, and install `Spellwright.dll` into `Data/SKSE/Plugins`.
4. Make sure the cleaned `Spellwright.esp` is in `Data` and ticked on.

## Test

1. Launch with `skse64_loader.exe` and **load an existing save**, not a new game.
2. A message appears: "Spellwright: test spells created." Open the Magic menu and find the four test spells. They may be spread across schools.
3. Check each one:
   - **Test 1: Fire Burst** (self, fire and forget, fire damage, 20 ft). Stand next to an NPC or creature and cast it. Report whether (a) the others in the radius take fire damage, and (b) **you** take damage. You can watch your health bar.
   - **Test 2: Healing Burst** (self, healing, 20 ft). First lower your health with the console: `player.damageav health 60`. Cast it. Report whether your health goes up, and whether a nearby follower or NPC is healed too.
   - **Test 3: Triple Beam** (aimed concentration, fire, frost and shock). Check that the Magic menu lists three effects, then cast it at something. Report which damage types appear.
   - **Test 4: Ironflesh** (self, armor at 1.5 times magnitude). Look at your armor rating before and after casting, and tell me both numbers.
4. Write down the **magicka cost shown** in the Magic menu for each test spell.
5. Save, quit to the desktop, start the game, and load the same save. There should be no "created" message. All four spells must still be there, with the same names and costs, and still work.

## What the log should show

First load, for each test spell:

```
Test 'Spellwright Test 1: Fire Burst': effect '...' taken from '...' (the source spell itself costs ...).
Slot 0 built: 'Spellwright Test 1: Fire Burst', 1 effect(s), casting type 1, delivery 0.
    effect 1: '...' magnitude ..., area 20, duration ....
    game price of the effects ..., curve x1 on the average, final cost ..., game now reports ..., hostile effects ...
```

After quitting and loading again:

```
Load: read 4 recipe(s) and N unlocked effect(s) from the save.
Slot 0 built: ...
Load: 4 recipe(s) rebuilt.
```

The log also lists every effect found in the spells your character knows ("Known effects: ..."). That list shows which effects each spell unlocks and which sliders each effect supports.

## Send me

- `Spellwright.log` after both tests.
- What you saw for each of the four checks above, and the four magicka costs from the menu.
- Anything odd: a missing spell, a wrong name, a crash on cast or on load.

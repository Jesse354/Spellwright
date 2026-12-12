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

## Test (build 3: a test matrix)

Load your save. Seven spells appear; the message "Spellwright: test spells created." may not show, so check the Magic menu. Raise your magicka first so cost doesn't get in the way: open the console with `~` and type `player.modav magicka 3000`.

For the fire and healing tests, stand a few steps from a friendly NPC (a guard or housecarl works; they may get angry). To read an NPC's health: open the console, click the NPC, and type `getav health`. Do that before and after each cast. For your own health, use the health bar.

| Spell | What to report |
|---|---|
| 1 Fire Self Area | NPC health before and after. Did you take damage? Any visible fireball or burst? |
| 2 Fire Touch Area | Same. Cast it at the NPC from arm's length. |
| 3 Fire Aimed Area | Same. Cast it at the ground near the NPC (a normal fireball). |
| 4 Heal Self Area | First run `player.damageav health 60`. Did you heal? Did the NPC (after `<NPC>.damageav health 30` with the NPC selected in the console)? |
| 5 Heal Self Plus Area | Same as 4. This one has two copies of the effect, one for you and one for everyone around you. |
| 6 Triple Beam | Cast it at the NPC for a second or two. Which damage types appear? Does the NPC lose health? |
| 7 Ironflesh | Armor rating before and after. |

Also write down the magicka cost shown for each spell.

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

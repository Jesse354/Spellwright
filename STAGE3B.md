# Spellwright build 5: crafting flow

Install: replace the DLL in BOTH the game folder and the Mod Organizer mod folder.
Start from a save in Dragonsreach (or anywhere) with Flames, Sparks, Healing known. Take the Grimoire from Farengar's desk.

Open: read the Grimoire (menu opens after you close the book), or press G while carrying it. Optional: Data/SKSE/Plugins/Spellwright.ini with `Hotkey=34` (DirectInput scan code).

Steps: pick spell -> name (TEMPORARY test name) -> magnitude -> duration (skipped if N/A) -> add another? -> review -> confirm.

Please test:
1. Make a copy of Flames (all steps), check it casts. Try Back at every step, and Cancel at every step.
2. Pick a magnitude value (one click; no duration step on concentration or instant spells): do the costs on the buttons match the final cost? Does the final cost match the spell menu (minus perk discount)?
3. Clone Fire Storm (self area) - does it burst around you, without hurting you?
4. Clone Grand Healing - does it heal you and people nearby?
5. Clone Fireball (aimed) - damage vs. described.
6. Add a second and third spell (same casting type and delivery only). Does the cost double/quadruple on average?
7. Save, reload: spells still there? Old test spells are removed (old save format).
8. Does the hotkey do nothing in combat or without the book?

Send Spellwright.log (Documents/My Games/Skyrim Special Edition/SKSE) plus what you saw, and the button codes logged as "Message box answered".

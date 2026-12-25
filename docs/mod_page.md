# Spellwright — Native Spellcrafting for Skyrim

**Forge your own spells. Combine elements. Weave magic the way the College of Winterhold forgot.**

Spellwright brings true, lore-friendly spellcrafting to *The Elder Scrolls V: Skyrim Special Edition / Anniversary Edition* using a native **SKSE + Address Library** C++ plugin. Unlike menu hacks or static pre-baked spell packs, Spellwright lets you combine effects, delivery types, magnitudes, and durations—and layers simultaneous visual effects and secondary projectiles natively on cast.

---

## Key Features
- **True Multi-Element Casting:** Combine spells like *Flames + Sparks* or *Firebolt + Ice Spike* into a single cast. Our native SKSE cast-event hook layers multiple hand `VisualEffect`s and fires secondary projectiles along your aim vector simultaneously.
- **Learn by Knowing:** Any vanilla spell you've already mastered unlocks its building blocks at the Spellwright's Lectern—no destructive disenchanting and no free endgame cheats.
- **Balanced Magicka & School Progression:** Custom spell costs, effect slots, and Novice-to-Master ceilings scale with your Skyrim magic skills and perks, with built-in guardrails against classic spellcrafting exploits.
- **Lore-Friendly World Integration:** Visit the **Spellwright's Lectern** in the College of Winterhold's Arcanaeum (with an optional Quick-Access power configurable in the SkyUI MCM).
- **Save-Safe Persistence:** Your crafted spells—complete with custom names and combined effects—persist cleanly across saves and reloads.

---

## Requirements (Minimal Dependencies)
1. **SKSE64** (matching your Skyrim SE 1.5.97 or AE 1.6.x runtime)
2. **Address Library for SKSE Plugins** (All-in-One SE or AE)
3. **SkyUI** (for the crafting menu and Mod Configuration Menu)

No external asset packs, no FNIS/Nemesis, and no merged NIF requirements.

---

## Installation
1. Install the three requirements above via your mod manager (MO2 or Vortex).
2. Install **Spellwright** and enable `Spellwright.esp`.
3. Launch Skyrim through SKSE64.
4. Visit the **Arcanaeum** at the College of Winterhold to use the Spellwright's Lectern—or enable *Quick-Access* in the SkyUI MCM to open it anywhere.

## Compatibility
- Built with **CommonLibSSE-NG** to support both Skyrim SE (1.5.97) and AE (1.6.x) from a single plugin.
- Does not overwrite vanilla spell records, perks, or NPC AI packages.
- Compatible with most spell packs and perk overhauls (Ordinator, Adamant, Mysticism, Apocalypse) with deeper patch support planned.

## Roadmap
- **v0.1 (Current Test Build):** Core SKSE dual-visual/projectile engine, starter Destruction/Restoration/Alteration components, College of Winterhold lectern + Quick-Access power, balanced cost formulas, and SkyUI menu.
- **v0.2:** Full Illusion & Conjuration component support, soul-gem crafting cost option, additional lectern locations (Dragonsreach, Hearthfire homes), and College NPC dialogue hooks.
- **v0.3:** Custom spell-tome scribing (gift crafted spells to followers!) and expanded third-party spell pack discovery.

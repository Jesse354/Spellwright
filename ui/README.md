# Spellwright UI & Icon Pack (`v0.1`)

Designed to feel 100% native to **SkyUI** and Skyrim SE/AE with zero extra UI dependencies.

## Two-Stage UI Plan
1. **v0.1 Testable Tonight — SkyUI MCM Crafting Menu (`mcm_layout.json`):**
   - Uses standard `SKI_ConfigBase` (SkyUI MCM) so `@Minecraft Engineer` can ship a working, testable spellcrafter tonight without needing Flash CS6/Scaleform compilation.
   - Includes **Craft Spell** (name, delivery type, primary + layered secondary effect sliders, live cost/tier/VFX preview, one-click Forge & Equip), **Grimoire** (manage crafted spells), and **Settings & Testing** (including a 1-click *Flames + Sparks* preset for tonight's test).
2. **v0.2 Dedicated Altar Menu — Scaleform SWF (`scaleform_spec.json`):**
   - 3-pane Nordic dark-glass crafting menu (`Interface/SpellwrightMenu.swf`) for the College of Winterhold Spellwright Altar, with controller + mouse/keyboard parity and clean `SKSE` C++ ↔ Scaleform JSON bridge calls.

## Custom Icons (`icons/`)
All icons are 128×128 transparent PNGs in SkyUI's monochrome-silver + subtle elemental tint style (ready for DDS/BC7 or SWF import), indexed in `icons/icons_manifest.json`.

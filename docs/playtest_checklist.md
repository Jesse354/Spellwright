# Spellwright — v0.1 Playtest & Combat QA Checklist

Use this checklist tonight to verify core stability, dual-visual casting, combat behavior, and anti-exploit guardrails.

---

## 1. Install & Startup Verification
- [ ] **Plugin Load:** Skyrim SE/AE launches cleanly with SKSE + Address Library + SkyUI + `Spellwright.dll` + `Spellwright.esp`.
- [ ] **SKSE Log Check:** `Spellwright.log` shows successful Address Library resolution, cast-event hook registration, and zero fatal errors.
- [ ] **MCM Registration:** "Spellwright" appears in the SkyUI Mod Configuration Menu with toggles functioning cleanly.
- [ ] **Access Paths:** Both the **Arcanaeum Spellwright's Lectern** and the **Quick-Access Lesser Power** open the crafting workflow without UI lockups or cursor freeze.

## 2. Core Spellcrafting & Dual-Visual Test (Signature Case: *Flames + Sparks*)
- [ ] **Craft & Equip:** Create a combined **Flames + Sparks** concentration spell, name it, equip it to left hand, right hand, and dual-cast.
- [ ] **Layered Hand Visuals:** Both fire and shock `VisualEffect`s play simultaneously on the casting hand while channeling, and **stop cleanly** the instant the player releases the cast button, runs out of magicka, or gets staggered.
- [ ] **Secondary Projectile / Aim Vector:** Secondary spell delivery fires along the exact player crosshair/aim vector (test in both **1st-person** and **3rd-person**, standing still, strafing, and aiming up/down slopes).
- [ ] **Damage & Secondary Effects:** Target takes both fire damage (with burn DoT) and shock damage (with magicka drain) at expected magnitudes—not double-applied or zeroed out.
- [ ] **Projectile + Projectile Combo (e.g., Firebolt + Ice Spike):** Both projectiles launch cleanly without colliding with each other or the player's own hitbox.

## 3. Combat & Skyrim Enemy Edge Cases
- [ ] **Enemy Wards:** Cast a combined elemental spell at a mage holding a Lesser/Steadfast Ward—verify the ward blocks/breaks properly instead of letting the secondary projectile bypass it completely.
- [ ] **Magic-Resistant & Immune Targets:** Test against a Draugr/undead, a Frost/Fire Atronach (elemental immunity), and a Dragon—verify partial immunity applies cleanly to the immune element while the other element still lands.
- [ ] **Dual-Casting & Impact Stagger:** Verify dual-cast scaling (if enabled) does not create an infinite stunlock loop on bosses or multiply secondary projectiles exponentially.
- [ ] **Followers & Friendly NPCs:** Cast near a follower and in a town—verify secondary projectiles respect friendly-fire/crime detection properly and don't trigger phantom bounties when casting self-buffs (e.g., *Healing + Oakflesh*).
- [ ] **Self-Targeted Combos:** Craft *Healing + Oakflesh*—verify both buffs apply to the player, show in Active Effects with accurate timers, and don't accidentally fire a hostile projectile.

## 4. Magicka Economy, Progression & Anti-Exploit Checks
- [ ] **Magicka Cost Accuracy (`avg * 2^(N - 1)`):** Displayed base magicka cost matches `avg(aspectCosts) * 2^(N - 1)` (1 aspect = `avg * 1`, 2 = `avg * 2` = sum, 3 = `avg * 4`, 4 = `avg * 8`), and actual magicka drained accounts for school skill/perks.
- [ ] **Per-Aspect Skill Bands (`0-19 / 20-39 / 40-59 / 60-79 / 80-100`):** Verify each aspect is capped by its own school's skill band (Novice `0-19`, Apprentice `20-39`, Adept `40-59`, Expert `60-79`, Master `80-100`) and a combined spell uses the highest cap among its included aspects.
- [ ] **Gamma's v0.1 Smoke-Test Presets:** Test `Stormfire Stream` (Flames + Sparks), `Stormfire Bolt` (Firebolt + Lightning Bolt), and `Battlemage Firebolt` (Firebolt + Self hybrid).
- [ ] **Out-of-Magicka Cutoff:** Channeling a combined concentration spell to 0 magicka cleanly terminates both primary and secondary visual/damage effects with no stuck hand VFX.
- [ ] **Skill XP Grant:** Casting a valid custom spell in combat grants appropriate Destruction/Restoration/Alteration XP without awarding 10x unintended XP per cast.
- [ ] **Exploit Sanity Checks:**
  - Cannot craft a 0-magicka or negative-cost spell.
  - Cannot stack duplicate identical effects past the slot/cap rules in `balance_formulas.json`.
  - 1-second duration or extreme magnitude sliders cannot bypass cost formulas or crash the engine.

## 5. Save / Reload & Unload Stability
- [ ] **Save & Reload Persistence:** Save the game with 2+ custom spells crafted (one equipped), quit to desktop, relaunch, and reload—verify crafted spells remain in the spellbook, keep their custom names, and cast with full dual visuals.
- [ ] **Fast Travel & Cell Transition:** Craft a spell, fast travel from Winterhold to Whiterun, enter an interior cell, and verify no lost forms or orphaned hand effects.
- [ ] **VFX Cleanup on Sheathe / Pause / Menu:** Sheathe hands mid-cast, open inventory mid-cast, and get shouted/ragdolled mid-cast—confirm zero stuck glowing hands or lingering audio loops.

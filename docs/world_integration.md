# Spellwright — World & Lore Integration Spec (v0.1)

## Design Philosophy
Spellwright should feel like a lost discipline of the College of Winterhold—not a console cheat menu. Players earn access to custom spellcraft through study and mastery of existing spells, while still having a clean quick-test option for v0.1 testing tonight.

---

## 1. Primary Crafting Station: The Spellwright's Lectern (Altar)
- **Location (v0.1 / Full):** Placed in the **College of Winterhold — Arcanaeum** (along the south study alcove near the Arcane Enchanter / bookshelves, avoiding navmesh choke points and Urag gro-Shub's desk).
- **Secondary Locations (v0.2+ roadmap):**
  - Arch-Mage's Quarters (unlocked after College questline)
  - Dragonsreach (Farengar's study, alongside his Arcane Enchanter)
  - Player Hearthfire / CC homes (buildable drafting-table option)
- **Visual Identity:** Uses a vanilla enchanted lectern / arcane pedestal base with a subtle pulsing rune glow so it stays zero-dependency on external asset packs.
- **Activation:** Pressing **Activate (`E`)** on the lectern opens the Spellwright crafting interface (SkyUI/Scaleform menu or v0.1 MCM/bridge flow).

## 2. Quick-Test Access for v0.1 Tonight
To let Jesse test immediately on any existing save without fast-traveling to Winterhold:
- **Lesser Power — *Invoke Spellwright's Lectern* (`SW_QuickCraftPower`):** Automatically granted (or toggleable in the Spellwright MCM under *Testing / Quick Access*). Casting it opens the Spellwright crafting menu from anywhere.
- **Starter Test Tome — *Spellwright's Primer* (`SW_PrimerTome`):** Optional spawnable book (also placed on the Arcanaeum lectern) containing brief in-universe notes from an unnamed Third Era battlemage on weaving dual-aspect incantations (e.g., binding fire and shock into a single release).
- **MCM Switch:** `Require Altar for Crafting` (default `OFF` in v0.1 test builds for convenience; default `ON` in public release).

## 3. Component Unlocking ("Learn by Knowing")
Players shouldn't start with Master-tier effects handed to them for free:
- **Core Rule:** Any vanilla spell the player already knows automatically unlocks its matching Spellwright component(s) (e.g., knowing *Flames* unlocks the Fire Concentration component; knowing *Sparks* unlocks the Shock Concentration component; knowing *Firebolt* unlocks Fire Projectile).
- **Deconstruction / Study Flavor:** Opening the lectern scans the player's known `SpellItem` list via SKSE/Papyrus and populates available components—no destructive "disenchanting" that deletes spells you want to keep.
- **School Skill Gating:** Aligns with Michael's `balance_formulas.json` (Novice → Master tiers, slot caps, and magnitude ceilings tied to the relevant Skyrim magic school skill).
- **Crafting Cost (Lore Sink):**
  - **v0.1:** Gold or Soul Gem charge optional (default free/gold-only in v0.1 for fast iteration; MCM toggleable).
  - **v0.2+:** Consumes a Filled Soul Gem scaled by spell tier (Petty/Lesser for Novice–Apprentice, Common/Greater for Adept–Expert, Grand for Master) or a configurable gold/paper-roll cost.

## 4. Lore-Friendly Naming & Tooltip Conventions
- **Default Auto-Name Generator:** Combines delivery + primary/secondary aspect if the player doesn't type a custom name (e.g., *Flames + Sparks* → **"Searing Arc"** or **"Cinderbolt"**; *Frostbite + Sparks* → **"Rime Surge"**).
- **Custom Naming:** Players can rename any crafted spell at the lectern; custom spells display a crisp summary of all combined effects, delivery type, school, and magicka cost in the standard Skyrim magic menu.
- **Merchant / NPC Hooks (v0.2+):**
  - Dialogue line or short radiant note from **Tolfdir** or **Faralda** pointing the player to the Arcanaeum lectern once they join the College.
  - **Urag gro-Shub** sells blank *Spellwright's Parchments* (optional crafting material if enabled in MCM).

## 5. Save Persistence & Load-Order Safety
- Custom crafted spells are persisted through SKSE co-save serialization (or persistent runtime form mapping managed by Engie's C++ plugin) so crafted spells survive save/reload without bloating the `.esp`.
- No edits to vanilla NPC AI packages or vanilla quest stages in v0.1 (minimizing conflicts with College overhauls like Obscure's or Magical College of Winterhold; lectern placement kept in a clean, easily patchable cell record).

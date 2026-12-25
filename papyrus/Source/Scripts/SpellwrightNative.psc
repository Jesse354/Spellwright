Scriptname SpellwrightNative Hidden Native

String Function PreviewTier(String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native
String Function PreviewCost(String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native
String Function PreviewSkillCheck(String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native
String Function PreviewVfx(String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native
String Function PreviewAntiExploit(String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native

Spell Function CraftSpell(String spellName, String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native
Spell Function CraftAndEquip(String spellName, String delivery, String primaryId, Float primaryMag, Int primaryDur, String secondaryId, Float secondaryMag, Int secondaryDur) global native

String[] Function GetEffectIds() global native
String[] Function GetCraftedSpells() global native
Bool Function DeleteCraftedSpellByIndex(Int index) global native
Function SetRuntimeOptions(Bool dualVfx, Bool requireAltar, Bool strictBalance) global native
Bool Function ReloadSpecs() global native

Scriptname SpellwrightQuickTestBook extends ObjectReference

Bool _granted = false

Event OnRead()
    if !_granted
        _granted = true
        Spell testSpell = SpellwrightNative.CraftAndEquip("Stormfire Stream", "concentration", "flames", 8.0, 1, "sparks", 8.0, 1)
        if testSpell != None
            Debug.Notification("Spellwright Quick-Test: Forged & equipped 'Stormfire Stream' (Flames + Sparks)!")
        else
            Debug.Notification("Spellwright Quick-Test: Open MCM > Spellwright to forge custom spells.")
        endif
    endif
EndEvent

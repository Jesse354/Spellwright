Scriptname SpellwrightAltarScript extends ObjectReference

Event OnActivate(ObjectReference akActionRef)
    if akActionRef == Game.GetPlayer()
        Debug.Notification("Spellwright Altar attuned — open Mod Configuration > Spellwright to forge your spell.")
    endif
EndEvent

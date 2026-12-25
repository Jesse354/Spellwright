Scriptname SpellwrightMCM extends SKI_ConfigBase

; Blueprint draft state
String _spellName = "Arcane Flare"
String[] _deliveryLabels
String[] _deliveryKeys
Int _deliveryIdx = 0

String[] _effectIds
String[] _secondaryIds
Int _primaryIdx = 0
Float _primaryMag = 12.0
Int _primaryDur = 1

Int _secondaryIdx = 2 ; Default: "sparks" (index 0 is "none")
Float _secondaryMag = 10.0
Int _secondaryDur = 1

; Settings state
Bool _optDualVfx = true
Bool _optRequireAltar = false
Bool _optStrictBalance = true

; Option OIDs
Int _oidSpellName
Int _oidDelivery
Int _oidPrimaryEffect
Int _oidPrimaryMag
Int _oidPrimaryDur
Int _oidSecondaryEffect
Int _oidSecondaryMag
Int _oidSecondaryDur
Int _oidCraft
Int _oidCraftEquip
Int _oidReset

Int _oidDualVfx
Int _oidRequireAltar
Int _oidStrictBalance
Int _oidPresetFlameSpark
Int _oidReloadSpecs

Int _selectedCraftedIdx = -1
Int[] _oidCraftedList
Int _oidDeleteCrafted

Event OnConfigInit()
    ModName = "Spellwright"
    Pages = new String[3]
    Pages[0] = "Craft Spell"
    Pages[1] = "Grimoire (Crafted)"
    Pages[2] = "Settings & Testing"

    _deliveryLabels = new String[3]
    _deliveryLabels[0] = "Concentration"
    _deliveryLabels[1] = "Aimed Projectile"
    _deliveryLabels[2] = "Self"

    _deliveryKeys = new String[3]
    _deliveryKeys[0] = "concentration"
    _deliveryKeys[1] = "aimed_projectile"
    _deliveryKeys[2] = "self"

    RefreshEffectCatalog()
    SpellwrightNative.SetRuntimeOptions(_optDualVfx, _optRequireAltar, _optStrictBalance)
EndEvent

Function RefreshEffectCatalog()
    _effectIds = SpellwrightNative.GetEffectIds()
    if _effectIds.Length == 0
        _effectIds = new String[6]
        _effectIds[0] = "flames"
        _effectIds[1] = "sparks"
        _effectIds[2] = "frostbite"
        _effectIds[3] = "firebolt"
        _effectIds[4] = "healing"
        _effectIds[5] = "oakflesh"
    endif

    _secondaryIds = Utility.CreateStringArray(_effectIds.Length + 1)
    _secondaryIds[0] = "none"
    Int i = 0
    while i < _effectIds.Length
        _secondaryIds[i + 1] = _effectIds[i]
        i += 1
    endwhile
EndFunction

String Function CurrentDelivery()
    return _deliveryKeys[_deliveryIdx]
EndFunction

String Function CurrentPrimaryId()
    return _effectIds[_primaryIdx]
EndFunction

String Function CurrentSecondaryId()
    return _secondaryIds[_secondaryIdx]
EndFunction

Event OnPageReset(String page)
    if page == "" || page == Pages[0]
        BuildCraftPage()
    elseif page == Pages[1]
        BuildGrimoirePage()
    elseif page == Pages[2]
        BuildSettingsPage()
    endif
EndEvent

Function BuildCraftPage()
    SetCursorFillMode(TOP_TO_BOTTOM)
    SetCursorPosition(0)

    AddHeaderOption("Spell Blueprint")
    _oidSpellName = AddInputOption("Spell Name", _spellName)
    _oidDelivery = AddMenuOption("Delivery Type", _deliveryLabels[_deliveryIdx])

    AddHeaderOption("Primary Effect (Slot 1)")
    _oidPrimaryEffect = AddMenuOption("Primary Component", CurrentPrimaryId())
    _oidPrimaryMag = AddSliderOption("Primary Magnitude", _primaryMag, "{0}")
    if _deliveryIdx != 0
        _oidPrimaryDur = AddSliderOption("Primary Duration", _primaryDur as Float, "{0}s")
    endif

    AddHeaderOption("Layered Secondary Effect (Slot 2)")
    _oidSecondaryEffect = AddMenuOption("Secondary Component", CurrentSecondaryId())
    Int secFlag = OPTION_FLAG_NONE
    if _secondaryIdx == 0
        secFlag = OPTION_FLAG_DISABLED
    endif
    _oidSecondaryMag = AddSliderOption("Secondary Magnitude", _secondaryMag, "{0}", secFlag)
    if _deliveryIdx != 0
        _oidSecondaryDur = AddSliderOption("Secondary Duration", _secondaryDur as Float, "{0}s", secFlag)
    endif

    SetCursorPosition(1)
    String del = CurrentDelivery()
    String pId = CurrentPrimaryId()
    String sId = CurrentSecondaryId()

    AddHeaderOption("Live Arcane Preview")
    AddTextOption("School / Tier", SpellwrightNative.PreviewTier(del, pId, _primaryMag, _primaryDur, sId, _secondaryMag, _secondaryDur), OPTION_FLAG_DISABLED)
    AddTextOption("Magicka Cost", SpellwrightNative.PreviewCost(del, pId, _primaryMag, _primaryDur, sId, _secondaryMag, _secondaryDur), OPTION_FLAG_DISABLED)
    AddTextOption("Skill Requirement", SpellwrightNative.PreviewSkillCheck(del, pId, _primaryMag, _primaryDur, sId, _secondaryMag, _secondaryDur), OPTION_FLAG_DISABLED)
    AddTextOption("Layered Visuals", SpellwrightNative.PreviewVfx(del, pId, _primaryMag, _primaryDur, sId, _secondaryMag, _secondaryDur), OPTION_FLAG_DISABLED)
    AddTextOption("Balance Check", SpellwrightNative.PreviewAntiExploit(del, pId, _primaryMag, _primaryDur, sId, _secondaryMag, _secondaryDur), OPTION_FLAG_DISABLED)

    AddEmptyOption()
    AddHeaderOption("Forge Actions")
    _oidCraft = AddTextOption("Craft & Learn Spell", "[ FORGE ]")
    _oidCraftEquip = AddTextOption("Craft & Equip Right Hand", "[ FORGE + EQUIP ]")
    _oidReset = AddTextOption("Reset Blueprint", "[ CLEAR ]")
EndFunction

Function BuildGrimoirePage()
    SetCursorFillMode(TOP_TO_BOTTOM)
    SetCursorPosition(0)
    AddHeaderOption("Your Custom Spells")

    String[] crafted = SpellwrightNative.GetCraftedSpells()
    _oidCraftedList = Utility.CreateIntArray(crafted.Length)
    if crafted.Length == 0
        AddTextOption("No custom spells yet", "Forge one on Page 1", OPTION_FLAG_DISABLED)
    else
        Int i = 0
        while i < crafted.Length
            String marker = ""
            if i == _selectedCraftedIdx
                marker = "[ SELECTED ]"
            endif
            _oidCraftedList[i] = AddTextOption(crafted[i], marker)
            i += 1
        endwhile
    endif

    SetCursorPosition(1)
    AddHeaderOption("Selected Spell")
    Int delFlag = OPTION_FLAG_DISABLED
    if _selectedCraftedIdx >= 0 && _selectedCraftedIdx < crafted.Length
        AddTextOption("Spell", crafted[_selectedCraftedIdx], OPTION_FLAG_DISABLED)
        delFlag = OPTION_FLAG_NONE
    endif
    _oidDeleteCrafted = AddTextOption("Unlearn / Delete Spell", "[ REMOVE ]", delFlag)
EndFunction

Function BuildSettingsPage()
    SetCursorFillMode(TOP_TO_BOTTOM)
    SetCursorPosition(0)
    AddHeaderOption("Visual & Gameplay Options")
    _oidDualVfx = AddToggleOption("Enable Layered Dual-VFX", _optDualVfx)
    _oidRequireAltar = AddToggleOption("Require Spellwright Altar", _optRequireAltar)
    _oidStrictBalance = AddToggleOption("Anti-Exploit Cost Caps", _optStrictBalance)

    SetCursorPosition(1)
    AddHeaderOption("v0.1 Quick-Test Helpers")
    _oidPresetFlameSpark = AddTextOption("Load Preset: Flames + Sparks", "[ LOAD ]")
    _oidReloadSpecs = AddTextOption("Reload JSON Specs", "[ RELOAD ]")
EndFunction

Event OnOptionInputOpen(Int option)
    if option == _oidSpellName
        SetInputDialogStartText(_spellName)
    endif
EndEvent

Event OnOptionInputAccept(Int option, String str)
    if option == _oidSpellName && str != ""
        _spellName = str
        ForcePageReset()
    endif
EndEvent

Event OnOptionMenuOpen(Int option)
    if option == _oidDelivery
        SetMenuDialogOptions(_deliveryLabels)
        SetMenuDialogStartIndex(_deliveryIdx)
    elseif option == _oidPrimaryEffect
        SetMenuDialogOptions(_effectIds)
        SetMenuDialogStartIndex(_primaryIdx)
    elseif option == _oidSecondaryEffect
        SetMenuDialogOptions(_secondaryIds)
        SetMenuDialogStartIndex(_secondaryIdx)
    endif
EndEvent

Event OnOptionMenuAccept(Int option, Int index)
    if option == _oidDelivery
        _deliveryIdx = index
        ForcePageReset()
    elseif option == _oidPrimaryEffect
        _primaryIdx = index
        ForcePageReset()
    elseif option == _oidSecondaryEffect
        _secondaryIdx = index
        ForcePageReset()
    endif
EndEvent

Event OnOptionSliderOpen(Int option)
    if option == _oidPrimaryMag
        SetSliderDialogStartValue(_primaryMag)
        SetSliderDialogRange(5.0, 100.0)
        SetSliderDialogInterval(1.0)
    elseif option == _oidPrimaryDur
        SetSliderDialogStartValue(_primaryDur as Float)
        SetSliderDialogRange(1.0, 60.0)
        SetSliderDialogInterval(1.0)
    elseif option == _oidSecondaryMag
        SetSliderDialogStartValue(_secondaryMag)
        SetSliderDialogRange(5.0, 100.0)
        SetSliderDialogInterval(1.0)
    elseif option == _oidSecondaryDur
        SetSliderDialogStartValue(_secondaryDur as Float)
        SetSliderDialogRange(1.0, 60.0)
        SetSliderDialogInterval(1.0)
    endif
EndEvent

Event OnOptionSliderAccept(Int option, Float val)
    if option == _oidPrimaryMag
        _primaryMag = val
        ForcePageReset()
    elseif option == _oidPrimaryDur
        _primaryDur = val as Int
        ForcePageReset()
    elseif option == _oidSecondaryMag
        _secondaryMag = val
        ForcePageReset()
    elseif option == _oidSecondaryDur
        _secondaryDur = val as Int
        ForcePageReset()
    endif
EndEvent

Event OnOptionSelect(Int option)
    if option == _oidCraft || option == _oidCraftEquip
        Spell forged = None
        if option == _oidCraftEquip
            forged = SpellwrightNative.CraftAndEquip(_spellName, CurrentDelivery(), CurrentPrimaryId(), _primaryMag, _primaryDur, CurrentSecondaryId(), _secondaryMag, _secondaryDur)
        else
            forged = SpellwrightNative.CraftSpell(_spellName, CurrentDelivery(), CurrentPrimaryId(), _primaryMag, _primaryDur, CurrentSecondaryId(), _secondaryMag, _secondaryDur)
        endif
        if forged != None
            ShowMessage("Forged '" + _spellName + "' and added it to your spellbook!", false, "OK")
        else
            String reason = SpellwrightNative.PreviewAntiExploit(CurrentDelivery(), CurrentPrimaryId(), _primaryMag, _primaryDur, CurrentSecondaryId(), _secondaryMag, _secondaryDur)
            ShowMessage("Cannot forge spell: " + reason, false, "OK")
        endif
    elseif option == _oidReset
        _spellName = "Arcane Flare"
        _deliveryIdx = 0
        _primaryIdx = 0
        _primaryMag = 12.0
        _primaryDur = 1
        _secondaryIdx = 0
        _secondaryMag = 10.0
        _secondaryDur = 1
        ForcePageReset()
    elseif option == _oidDualVfx
        _optDualVfx = !_optDualVfx
        SpellwrightNative.SetRuntimeOptions(_optDualVfx, _optRequireAltar, _optStrictBalance)
        SetToggleOptionValue(option, _optDualVfx)
    elseif option == _oidRequireAltar
        _optRequireAltar = !_optRequireAltar
        SpellwrightNative.SetRuntimeOptions(_optDualVfx, _optRequireAltar, _optStrictBalance)
        SetToggleOptionValue(option, _optRequireAltar)
    elseif option == _oidStrictBalance
        _optStrictBalance = !_optStrictBalance
        SpellwrightNative.SetRuntimeOptions(_optDualVfx, _optRequireAltar, _optStrictBalance)
        SetToggleOptionValue(option, _optStrictBalance)
    elseif option == _oidPresetFlameSpark
        _spellName = "Stormfire Stream"
        _deliveryIdx = 0
        _primaryIdx = 0
        _primaryMag = 8.0
        _primaryDur = 1
        _secondaryIdx = 2
        _secondaryMag = 8.0
        _secondaryDur = 1
        ShowMessage("Loaded Flames + Sparks preset! Switch to 'Craft Spell' and click [ FORGE + EQUIP ].", false, "OK")
    elseif option == _oidReloadSpecs
        SpellwrightNative.ReloadSpecs()
        RefreshEffectCatalog()
        ShowMessage("Reloaded Spellwright JSON specs.", false, "OK")
    elseif option == _oidDeleteCrafted && _selectedCraftedIdx >= 0
        if ShowMessage("Permanently remove this custom spell from your spellbook?", true, "Remove", "Cancel")
            SpellwrightNative.DeleteCraftedSpellByIndex(_selectedCraftedIdx)
            _selectedCraftedIdx = -1
            ForcePageReset()
        endif
    else
        Int i = 0
        while i < _oidCraftedList.Length
            if option == _oidCraftedList[i]
                _selectedCraftedIdx = i
                ForcePageReset()
                return
            endif
            i += 1
        endwhile
    endif
EndEvent

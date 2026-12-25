{
  SSEEdit (xEdit) Pascal Script: BuildSpellwrightESP.pas
  Generates a clean, ESL-flagged Spellwright.esp containing:
    1. SpellwrightMCMQuest (QUST, Start Game Enabled, attaches SpellwrightMCM script)
    2. SpellwrightAltar (ACTI, attaches SpellwrightAltarScript)
    3. SpellwrightQuickTestTome (BOOK, attaches SpellwrightQuickTestBook)

  Usage:
    - Open SSEEdit with Skyrim.esm + SkyUI_SE.esp loaded.
    - Right-click any record -> Apply Script -> BuildSpellwrightESP.
    - Save Spellwright.esp and compile papyrus/Source/Scripts/*.psc with Creation Kit / Caprica.
}
unit BuildSpellwrightESP;

function Initialize: integer;
var
  f, gQust, q, vmad, script, gActi, altar, gBook, tome: IInterface;
begin
  f := AddNewFileName('Spellwright.esp', True); // True = ESL-flagged
  if not Assigned(f) then begin
    AddMessage('Failed to create Spellwright.esp');
    Result := 1;
    Exit;
  end;

  AddMasterIfMissing(f, 'Skyrim.esm');
  AddMasterIfMissing(f, 'SkyUI_SE.esp');

  // 1. SkyUI MCM Quest
  gQust := Add(f, 'QUST', True);
  q := Add(gQust, 'QUST', True);
  SetElementEditValues(q, 'EDID', 'SpellwrightMCMQuest');
  SetElementEditValues(q, 'FULL', 'Spellwright Configuration');
  SetElementNativeValues(q, 'DNAM\Flags', 1); // Start Game Enabled

  vmad := Add(q, 'VMAD', True);
  SetElementNativeValues(vmad, 'Version', 5);
  SetElementNativeValues(vmad, 'Object Format', 2);
  script := ElementAssign(ElementByPath(vmad, 'Scripts'), HighInteger, nil, False);
  SetElementEditValues(script, 'scriptName', 'SpellwrightMCM');

  // 2. Spellwright Altar Activator
  gActi := Add(f, 'ACTI', True);
  altar := Add(gActi, 'ACTI', True);
  SetElementEditValues(altar, 'EDID', 'SpellwrightAltar');
  SetElementEditValues(altar, 'FULL', 'Altar of the Spellwright');

  // 3. Quick-Test Tome
  gBook := Add(f, 'BOOK', True);
  tome := Add(gBook, 'BOOK', True);
  SetElementEditValues(tome, 'EDID', 'SpellwrightQuickTestTome');
  SetElementEditValues(tome, 'FULL', 'Spellwright Field Primer (Quick-Test)');

  AddMessage('Created ESL-flagged Spellwright.esp successfully! Attach scripts & compile .psc -> .pex.');
  Result := 0;
end;

end.

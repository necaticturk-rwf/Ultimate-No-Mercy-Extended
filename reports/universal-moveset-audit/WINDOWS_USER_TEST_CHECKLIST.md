# Windows user test checklist

## Now (Phase 1): one log, no installation needed

1. Start the game and play one exhibition match with an imported Saturday Night wrestler (for example Sting or Lex Luger)
   against anyone.
2. Press the taunt directions a few times. Note whether you see Kurt Angle's kneeling taunt.
3. Quit the game.
4. Open `%LOCALAPPDATA%\NoMercyRecompiled\` (type it into the Explorer address bar). If the game folder has `portable.txt`,
   open the game folder instead.
5. Send `NoMercyRecompiled.log`. It contains no personal data beyond folder names.

Purpose: the `[moves]` and `[wrestlers]` lines show whether own animations load and play
(RUNTIME_CARRIER_INVESTIGATION.md).

## After the 3.0 package (Phase 4)

1. Open the importer, choose the game folder, then choose **Moveset ve Taunt Denetimi / Onarımı**.
2. Run the read-only audit. Nothing may change in the game folder.
3. Select one wrestler and preview. The screen must say "Bu yalnızca önizlemedir. Henüz oyun dosyalarında değişiklik
   yapılmadı."
4. Apply with **Seçili Düzeltmeleri Uygula** and confirm the success message.
5. In game, check:
   - the taunts;
   - the finisher;
   - three grapples;
   - that a move you edited yourself is unchanged.
6. Repeat with all wrestlers of one source.
7. Check Edit Mode, a saved game, Story Mode, the select screen and an arena.
8. Try "Son rötuşu geri al" once.

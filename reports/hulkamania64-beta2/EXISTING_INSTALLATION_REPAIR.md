# Hulkamania 64 Beta 2 — existing installation repair

Date: 2026-12-22. Status: **Implemented**, **Build verified** (Windows cross-compile). The scenario tests below ran on
Linux, through the same planner and transaction code with a POSIX test shim for the eight Win32 calls involved. Not yet
run on Windows, not in game.

## What it does

Button in `Ultimate No Mercy Importer.exe`: **"Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle"**. CLI:
`ri_cli hulkamania-repair-preview|hulkamania-repair-apply <game> [preview-id] [--overwrite] [--rom file] [ids...]`.

1. **Find:** installed Hulkamania wrestlers are found by their permanent IDs (`hulkamania64_beta2_XXXX`, the same
   stock-loader ID folding the roster polish uses). The source is checked in `wrestler.json` → `source` (game title,
   ROM SHA-256, source code). A folder that fails the check is refused, not changed.
2. **Selection:** the checked, installed Hulkamania wrestlers in the list. With none checked, every installed one
   (select-all).
3. **Regenerate twice:** for each wrestler the importer writes, into a temporary folder, (a) what this build writes
   and (b) what the earlier build (prerelease 0e96970) wrote. Switches: `HulkamaniaBeta2Rom::set_legacy_image`, which
   leaves the boot flag clear, and `WM_HACK_LEGACY_TAUNTS`. Output (b) was checked byte for byte against the earlier
   build's output.
4. **Three-way merge, field by field:**

   | Item | Earlier build's value → | User's own value → |
   | --- | --- | --- |
   | `model/` folder (textures, palettes, descriptors; one unit, because file names follow contents) | replaced; parts the new model no longer has are deleted | **conflict**, kept |
   | `photo.bin`, `photo_c1..c3.bin` | replaced | **conflict**, kept (custom portrait) |
   | `moves.json` taunt slots 227–235 (slot + record) | replaced slot by slot | **conflict** per slot, kept; the other slots are never touched |
   | `wrestler.json` `moveset` (packed Edit Mode set) | replaced in place; the rest of the file is untouched, comments included | **conflict**, kept |
   | `conversion.json` (diagnostics) | renewed with the model | renewed only if it is still the importer's report for this ID |

   Never read or written: names, stats, abilities, AI, `wrestler.override.json`, `moves/`, `theme.*`, entrance videos,
   saves, Story Mode, settings, controls, `select_pages.json`, other wrestlers' folders.
5. **Preview** lists the planned changes and conflicts. If conflicts exist, the GUI asks whether to overwrite them.
   The default is No: the user's edits are kept.
6. **Apply** reuses the roster polish transaction:
   - a backup journal in `.unm-roster-polish-backups/`, with `.before` copies of every file;
   - each file is published atomically and read back;
   - on any failure, automatic rollback.
   An unfinished journal blocks new work until it is rolled back. **"Son rötuşu geri al"** restores the last repair.
   A file changed after the repair blocks the rollback of its wrestler only.
7. **Idempotent:** a second run finds every item as current and changes nothing. A fresh import made with this build
   needs no repair.

## Scenario tests (27/27 passed)

Fixture: an installation with Hogan, Tony Atlas, Rocky Johnson, Adrian Adonis and Junkyard Dog as the earlier build
installed them, plus saves, settings, a custom `theme.mp3` and an entrance video.

| # | Scenario | Result |
| --- | --- | --- |
| 1 | Select-all preview: 192 files, 63 updates, 0 conflicts. The apply step published every file and read it back. Each result equals a fresh import of this build. Files outside the Hulkamania folders were unchanged. | Pass |
| 2 | Repeated repair: `unchanged`, 0 files | Pass |
| 3 | Rollback preview and apply: the installation is byte-identical to before the repair | Pass |
| 4 | Partial selection (Junkyard Dog only): only his folder changes; it equals a fresh import | Pass |
| 5 | User edits: JYD taunt slot 228 edited, Atlas custom attire-4 portrait, Hogan name/height edited, Adonis `wrestler.override.json`, Rocky `theme.mp3` + video, saves, settings. Result: edited slot and portrait reported as conflicts and **kept**; other JYD slots updated; Hogan's name/height kept and his moveset updated; media/override/saves/settings untouched | Pass |
| 5b | Overwrite chosen: the conflicts become changes; media still untouched. Rollback then restores the user's edits | Pass |
| 6 | Duplicate folder for one permanent ID: the wrestler is refused, nothing merged into either folder | Pass |
| 7 | Interrupted update (journal without completion marker): new work blocked with `recovery_required`; recovery restores the pre-update files exactly | Pass |
| 8 | Fresh import of JYD and Atlas with this build, then repair: nothing to do | Pass (import status `partial`: entrance music needs game files the fixture lacks) |

ROM-free CI check added to `test_hulkamania.ps1`: without the verified ROM, or with a wrong external file, the repair
is refused and writes no file and no backup.

## Limits

- A wrestler installed by a build **before** 0e96970 (none could import Hulkamania wrestlers) or with a hand-modified
  model folder is reported as a conflict. It is not changed unless the user chooses overwrite.
- The old own-animation files in `moves/` stay on disk. They are not referenced by the repaired taunt slots and are
  harmless. They are not deleted, because nothing is deleted without the user's approval.
- Runtime: **Awaiting physical Windows gameplay validation**.

## 2.0.1 update (2026-12-23): the user's Windows test of 2.0 FAILED

- **2.0 result.** The repair closed the importer silently after the scan. Cause: the window's preview text read a
  missing `profile` field ([REPAIR_CRASH_2_0_1.md](REPAIR_CRASH_2_0_1.md)). No file of the installation was changed.
- **Preview is read-only.**
  - Regenerated outputs go to `%TEMP%\unm-hulkamania-repair-*`, one wrestler at a time.
  - The only file written in the game folder before confirmation is the diagnostics log in
    `import-reports\diagnostics`.
  - Wrestler folders, saves, `select_pages.json`, stories and settings are untouched. The tests check this by hash.
- **Apply is unchanged from 2.0:** backup, journal, write, read back, mark complete; rolled back on any error.
- **Interrupted updates.** A journal without `complete` makes the next preview `recovery_required`. The user must roll
  back before new work; an interrupted repair is never taken as a success.
- **New in the preview report:**
  - `file_changes[]`: path, action, installed SHA-256 and corrected SHA-256;
  - `override_masks` and `override_note` per wrestler;
  - `profile` in `packs`.
- **Progress hook.** `RepairHooks::progress` receives phases `convert`, `convert_earlier`, `compare` and `done`.
  Returning false stops the scan before any write.
- **Test mode** (`RepairHooks::fixture`, CI only): the regenerated outputs are read from a synthetic fixture instead of
  the ROM.

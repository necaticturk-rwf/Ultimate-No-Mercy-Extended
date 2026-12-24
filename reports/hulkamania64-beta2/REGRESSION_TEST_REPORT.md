# Hulkamania 64 Beta 2 accuracy update — regression test report

Date: 2026-12-22/23. Commit: see DEVELOPMENT_HISTORY. Labels as in CLAUDE.md.

## Earlier adapters: converted output before vs after (cloud, Linux build of the shared converter)

Two builds of the same driver: one from HEAD (0e96970 + memory commit 6c93b2f) sources, one from the working tree. Each
wrestler was written with both profiles (Original ROM Accurate, Enhanced Wrestler Authenticity). Output compared file
by file.

| Source | Wrestlers × profiles | Failures | Files that differ |
| --- | --- | --- | --- |
| WCW Saturday Night Remastered USA v1.0 | 58 × 2 | 0 | **0** (byte-identical, conversion reports included) |
| ECW House Party Mixtape SK v1.2 | 64 × 2 | 0 | **0** |
| Monday Night Raw 1.1 | — | — | **not run**: the ROM is not in the private data repository. By construction it is unchanged: the new taunt block runs only when the source game is Hulkamania, the legacy bit is never set by an import, the boot flag lives in `HulkamaniaBeta2Rom`. |

## Hulkamania

| Check | Result |
| --- | --- |
| 79 of 79 supported wrestlers convert (staging) | Pass |
| Earlier-build output reproduced byte for byte (`--legacy`, 3 wrestlers checked against the 0e96970 output) | Pass |
| moves.json differs only in slots 227–235; wrestler.json only in `moveset` | Pass (all 79) |
| Movesets, finishers, AI, abilities outside taunt slots | unchanged (all 79) |
| Appearance audit, 316 attires | see WRESTLER_APPEARANCE_AUDIT.md |
| Repair scenarios | 27/27, see EXISTING_INSTALLATION_REPAIR.md |

## Roster and arena capacity (Source verified)

- `exe/.../arcade_pages.cpp` keeps at most 32 named pages from `select_pages.json`; groups past them are cut. With the
  default `"unlisted": "append"`, `mod/src/roster.c` puts every wrestler the pages leave out onto MORE pages, and a
  layout beyond 32 pages switches to the ring/window layout (`json_cut` → `ring_layout`). **No installed wrestler is
  silently dropped.**
- Only with `"unlisted": "hide"` would wrestlers on cut pages be hidden. The importer already warns about this
  (`capacity_warning`, "Mevcut hide ayarı taşan karakterleri gizleyebilir"). No change was needed. The correction
  would be in the game EXE (no game rebuild in this milestone).
- Duplicate IDs: the import refuses installed IDs (`existing`), and the repair refuses an ID found in two folders.
- Edit Mode: the repaired packed `moveset` is the converter's own round-trip-checked value (`packed_slot_roundtrip`).
- Arenas: none written, so existing arenas and arena selection are untouched.
- Runtime check of the select pages: **Awaiting physical Windows gameplay validation**.

## Builds

| Build | Result |
| --- | --- |
| llvm-mingw cross-compile: `ri_cli.exe`, `Ultimate No Mercy Importer.exe` | Build verified (no errors) |
| GitHub Actions Windows x64 (one final run) | Success: run 51204516192, prerelease `hulkamania64-beta2-importer-eba7d232626c` |

## Not tested here

- Windows GUI flow (button, dialogs). Wine does not start on this cloud kernel (`wineboot` segfaults).
- In game: skin tones, taunts, select pages, Edit Mode, Story Mode, saves. **Awaiting physical Windows gameplay
  validation.**

## 2.0.1 hotfix tests (2026-12-23)

| Suite | Where | Result |
| --- | --- | --- |
| 2.0 real-ROM repair scenarios (27) | Linux, POSIX Win32 shim | 27/27 |
| Synthetic installation (58 SN, 67 MNR, 64 ECW, 34 Hulkamania; edits, media, overrides, broken/missing JSON; 72 checks) | Linux shim | 72/72 |
| `test_repair_windows.ps1` against a Linux stand-in (script check) | Linux | 69/72; the 3 failures need Windows (file locks, "Windows" version line) |
| Real ROM: hashes the repair writes for the 4 reported wrestlers vs a fresh 2.0 import | Linux shim | all files match (conversion.json excluded) |
| `test_repair_windows.ps1` on the packaged `ri_cli.exe` | **Windows runner** (run 51404091705) | 72/72 |
| `test_wndproc_exception.ps1` (2.0 crash mechanism) | **Windows runner** | unguarded: ended by itself, 0xC0000409; guarded: survived |
| `test_importer_gui.ps1` (Win32-message automation of the packaged window: repair, conflict question, preview, apply, result) | **Windows runner** | 14/14 |
| Physical test on the user's PC | user | **awaiting** |

The Linux results are not Windows GUI validation.

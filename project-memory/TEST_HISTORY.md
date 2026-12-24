# Test history

Each entry records: date, branch/commit, test kind, environment, result.

"Real ROM" means the exact authorised ROM was used in the cloud scratch area. "Windows" means real Windows (CI runner or the user's PC). "In-game" means observed inside Ultimate No Mercy.

## Automated test scripts (run on the Windows CI runner)

| Script | What it covers |
| --- | --- |
| `tools/romimport/native/test_saturday_night.ps1` | Saturday Night preview: synthetic missing/corrupt inputs, bounds, fingerprints, byte orders |
| `tools/romimport/native/test_polish_recovery.ps1` | Polish apply/recovery: backups and user overrides preserved |
| `tools/romimport/native/test_roster_scan.ps1` | ROM-free roster scan/import: wrong ROMs refused, user folders untouched |
| `tools/romimport/native/test_hulkamania.ps1` | ROM-free Hulkamania checks (list below) |
| `tools/romimport/native/test_repair_windows.ps1` | (2.0.1) Repair on the packaged `ri_cli.exe`, real Windows file system, synthetic installation in a Unicode path with spaces. Covers read-only preview, hashes, user data, selections, missing or invalid ROM, locked and read-only files, failed and interrupted updates, rollback, repeat. |
| `tools/romimport/native/test_wndproc_exception.ps1` | (2.0.1) Evidence: an exception escaping a window procedure ends an unguarded window; the guarded one survives |
| `tools/romimport/native/test_importer_gui.ps1` | (2.0.1) Win32-message automation of the packaged window. Missing-ROM message (no silent exit); the full repair (confirm, conflict question, preview text, apply, success message); files and diagnostics logs checked |

`test_hulkamania.ps1` checks:

- A wrong-fingerprint "HULKAMANIA 64 BETA 2" header in z64, v64 and n64 order is refused, with no wrestlers or arenas.
- A truncated file is ignored.
- `hulkamania-scan` refuses a wrong file and a folder.
- `roster-import --rom` with a wrong file fails on SHA-256.
- `--arena` without a ROM fails.
- No wrestlers, arenas, `select_pages.json` or `import-reports` are created.

## 2026-12-24 — Universal moveset Phase 2 (branch `feature/universal-moveset-taunt-overhaul`, b779b19)

| Test | Environment | Result |
| --- | --- | --- |
| Legacy byte-identity, fix bits 15 / 31 / 47 | Linux, real ROMs | identical (204 / 204 / 82 record files) |
| V3 Tier A protection, both profiles | Linux, real ROMs | 0 exact rows lost; 17 derived rows moved to another byte-identical move |
| V3 validity (move IDs, packer round trip, polish items, CPU picks) | Linux, real ROMs | passed |
| Windows cross-compile of the converter | llvm-mingw | Build verified |
| movelog_check.py self-test | Linux | passed |
| Windows CI / GUI / in-game | — | not run (Phase 4) |

## 2026-12-24 — Universal moveset audit Phase 1 (branch `feature/universal-moveset-taunt-overhaul`)

| Test | Environment | Result |
| --- | --- | --- |
| Importer 2.0.1 repair on the user's installation | Windows (user's PC), in-game | **User tested, approved**: corrections visible after applying the preview; remaining Hulkamania wrestlers repaired; appearance problems resolved |
| `move_index()` dump from real SN, ECW and Hulkamania ROMs | Linux, real ROMs | 2,875 target moves, identical across the three |
| SN 58 + ECW 64 full import, Hulkamania 79 (2.0 import) audited | Linux, real ROMs | 38,262 slot rows; reports in `reports/universal-moveset-audit/` |
| Monday Night Raw | — | Blocked (no ROM) |
| Windows build | — | not run (read-only phase) |

## 2026-12-23 — Importer 2.0.1 repair crash hotfix (branch `claude/nice-galileo-hjfu67`)

| Test | Environment | Result |
| --- | --- | --- |
| **Importer 2.0 repair, user's PC** | Windows (user) | **FAILED**: the window closed after the scan; no preview or message; nothing changed in game |
| 2.0's preview reads on a real 2.0 repair report | Cloud, real ROM | `out_of_range.403 key 'profile' not found` (the crash) |
| 27 real-ROM repair scenarios | Linux shim | 27/27 |
| Synthetic installation, 72 checks (`rt/fx_scen.py`, scratch) | Linux shim | 72/72 |
| `test_repair_windows.ps1` against a Linux stand-in | Linux pwsh | 69/72 (3 Windows-only checks) |
| Four reported wrestlers: repair hashes vs a fresh 2.0 import | Cloud, real ROM | all match (conversion.json excluded) |
| Peak memory, real-ROM preview of 4 wrestlers | Linux | 244 MB |
| `test_repair_windows.ps1` on the packaged ri_cli.exe | Windows CI runner (run 51404091705, 288c65b) | **72/72** (incl. locked file refused, read-only file rolled back, interrupted update → recovery) |
| `test_wndproc_exception.ps1` | Windows CI runner | unguarded window ended by itself with 0xC0000409 (the 2.0 silent close); guarded window survived (exit 42) |
| `test_importer_gui.ps1` (packaged window via Win32 messages) | Windows CI runner | **14/14**: missing-ROM message, no silent exit; full repair through the window; files and logs verified. An earlier UI Automation version could not see the controls on the runner (run 51401914241), replaced. |
| Physical repair + in-game check | Windows (user) | pending |

## 2026-12-22/23 — Hulkamania accuracy overhaul (branch `claude/nice-galileo-hjfu67`)

| Test | Environment | Result |
| --- | --- | --- |
| Appearance audit, 79 wrestlers × 4 attires, per-part palettes old vs new | Cloud, real ROMs, `DUMP_PAL` capture | 316 audited, 231 corrected, 0 wrestlers with mixed skin sets after (16 before) |
| JYD / Atlas / Rocky / Adonis portraits | Cloud, rendered montage | dark ×3; Adonis light, blond 1–3, black hair 4 |
| Taunt statistics 79 × slots 227–235 | Cloud staging reports | 679 filled: 444 exact, 235 closest (min 58 %, median 100 %), 0 fallback; Angle 01 272 → 0 |
| `--legacy` regeneration vs 0e96970 output | Cloud | byte-identical (3 wrestlers) |
| Repair scenarios (`scen.py`) | Linux build with POSIX Win32 shim | 27/27 pass (select-all, repeat, rollback, partial, user edits kept, overwrite + rollback, duplicate ID, interrupted recovery, fresh import) |
| SN 58×2 and ECW 64×2 conversions, HEAD vs working tree | Cloud | 0 differing files |
| MNR regression | — | Not run (ROM not available) |
| Cross-compile ri_cli.exe + GUI (llvm-mingw) | Cloud | Build verified |
| Wine GUI run | Cloud | Not possible (wineboot segfaults on this kernel) |
| GitHub Actions Windows x64 (eba7d23) | Windows CI | Success, run 51204516192 (incl. new repair refusal check) |
| In game | — | Awaiting physical Windows gameplay validation |

New CI check in `test_hulkamania.ps1`: the repair without the verified ROM, or with a wrong `--rom` file, is refused
and writes no file and no backup.

## 2026-12-22 — Hulkamania wrestler conversion (branch `claude/nice-galileo-hjfu67`)

| Test | Environment | Result |
| --- | --- | --- |
| Model capture probe, all 82 named | Cloud, real ROM, native Linux build | 80 captured; 0x0106 and 0x0D0D fail at pc 0x8001903C (index outside RAM via hook 0x8045F190). |
| Full wrestler conversion with the repository code (`hulkamania-pilot`, same writer as the importer) over all 82 | Cloud, real ROM + No Mercy Rev 1, staging folders | **79 stock_wrestler_folder**, 3 refused as unsupported. Every folder has wrestler.json, moves.json, conversion.json, model/model.json and 4 portraits. No portrait repeats across wrestlers. Moveset 14,293/14,993 occupied slots (≈ 95.3 %). Music failed for all (no bank known); video: 50 no frame list, 29 none. |
| Portrait inspection | Cloud, rendered 64×64 CI4 to PNG | Pass: each portrait shows a distinct wrestler; Hulk Hogan's 4 costumes and Owen Hart's 4 singlets differ as expected. Visual check only. |
| Cross-compile `Ultimate No Mercy Importer.exe` + `ri_cli.exe` | Cloud, llvm-mingw | Build verified, no errors. Not run (no Wine). |
| Native `-Wall` compile of hulkamania_rom.cpp / hulkamania_source.cpp | Cloud | No warnings. |
| Windows CI run (build + four ROM-free test scripts + package), commit 0e96970 | GitHub Actions | **Pass.** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/51077378905 — ZIP listed: 13 files, no ROM data. |
| Install into a real game folder through `import_game` | — | **Pending** (Windows-only code path; needs the user). |
| In-game test of imported Hulkamania wrestlers | — | **Pending** (user). |

## 2026-12-13 — Hulkamania 64 Beta 2 (branch `claude/nice-galileo-hjfu67`)

| Test | Environment | Result |
| --- | --- | --- |
| Private release access, asset download, SHA-1/SHA-256 | Cloud | Pass. The asset matches the release digest. |
| Adapter constructor on the real ROM | Cloud, native Linux build of the adapter | Pass. 217 records, 82 named, 16 arenas. Invariants hold: ord == slot, unique IDs, 200/30-byte moves/abilities. |
| WrestleMania 2000 ROM fed to the Hulkamania file factory | Cloud | Refused (correct). |
| `hulkamania-scan` JSON | Cloud, real ROM | Valid JSON after label sanitising. |
| Moveset pilot over all 82 named records | Cloud, real ROM + No Mercy Rev 1 | 81 converted. Sherri fails on stance 6. 11,075 occupied slots, 1,042 unmapped (≈ 90.6 % mapped). Experimental, staging only. |
| Model capture probe | Cloud, real ROM | Blocked. Stops at hook 0x8041E9D0. (Superseded 2026-12-22, see above.) |
| Cross-compile `Ultimate No Mercy Importer.exe` and `ri_cli.exe` (llvm-mingw, x86_64-w64-mingw32) | Cloud | Build verified. The EXEs were not run (wine unavailable in the sandbox). |
| Native `-Wall` compile of the new adapter files | Cloud | No warnings. |
| Windows CI run (build + four test scripts + package), commit b519d87 | GitHub Actions windows-2022 | **Pass.** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49142129156 — test_saturday_night, test_polish_recovery, test_roster_scan and test_hulkamania passed; the ZIP was published. The ZIP was listed: 13 files, no ROM data. |
| GUI on Windows (prerelease b519d8744417) | User's Windows installation, 2026-12-22 | **User tested: pass.** Hulkamania was scanned. Two arenas were selected (SNME, In Your House). The report has both as `unsupported`, and nothing was added to the game (expected). `select_pages` was skipped. The ECW content and the rest of the existing installation behaved as before. |
| In-game test | — | Not applicable yet (nothing installable). (Superseded 2026-12-22.) |
| Regression of SN / MNR / ECW on a real installation | User, 2026-12-22 | Partially user tested. The user reports that the ECW content and the existing installation work as before. A fresh SN/MNR/ECW import with the new EXE was not run. |

## Earlier sessions (from repository reports)

- **2026-12-08, Saturday Night.**
  - Real ROM; Windows 0.87.0 EXE under Wine, headless.
  - 58 imports registered.
  - Singles, Tag, Triple Threat, Arcade Royal Rumble, Survivor and a Custom Story title match reached.
  - Edit Mode loaded Pillman's model.
  - Edit Mode save/reload and Battle Royal: unverified.
- **2026-12-08, Monday Night Raw 1.1.**
  - 67/67 created and rescanned.
  - Matches: Singles, Tag, Triple Threat, Survivor, Royal Rumble, Custom Story Fatal Four Way.
  - The 1,785-folder capacity test refused correctly.
  - See `reports/monday-night-raw-1.1/COMPATIBILITY_REPORT.md`.
- **2026-12-09, Combined polish v2.** Preview and apply matched. Backups and overrides were preserved. See `reports/combined-polish-v2/REGRESSION.md`.
- **2026-12-09, ECW House Party SK v1.2.**
  - 64/76 installed, all partial.
  - Matches: CPU Singles, Tag, Handicap, Triple Threat, Arcade Royal Rumble.
  - The existing 125 SN+MNR wrestlers were unchanged.
  - See `reports/ecw-house-party-sk-v1-2/SUMMARY.md`.

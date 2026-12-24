# Regression test report (Phase 1, 2026-12-24)

Phase 1 is read-only and adds one read-only function (`WmHackMoveConverter::move_index`). No import output changes.

| Check | Environment | Result |
| --- | --- | --- |
| `move_index()` compiles with the engine | Linux (g++) | Build verified |
| Move index dumped from the three real source ROMs | Linux, real ROMs | 2,875 target moves each; identical target part across sources |
| Saturday Night 58 and ECW 64 imported with the current converter | Linux, real ROMs | 122 records, all with conversion reports |
| Audit over 201 records (SN, ECW, Hulkamania) | Linux | 38,262 slot rows; every class is the converter's own value |
| User installations | — | not read, not changed |
| Windows build | — | not run (no product change in Phase 1) |

Phase 2 and 3 add byte-identity checks:
- every Tier A row unchanged;
- legacy outputs reproducible for the three-way repair;
- no invalid move ID;
- every packed moveset round-trips through the stock packer.

The Windows-native suites of 2.0.1 are extended for the new repair.

## Phase 2 (2026-12-24, commit b779b19)

Real ROMs (Saturday Night, ECW House Party SK v1.2, Hulkamania 64 Beta 2, No Mercy Rev 1), converted on Linux with
`tools/romimport/audit/conv_dump.cpp` and checked with `moveset_regression.py`. **Source verified only**: no Windows run,
no game run.

| Check | Result |
| --- | --- |
| Legacy output, fix bits 15 (Original ROM Accurate) | **byte-identical** to the build before Phase 2: 58 + 64 + 82 records |
| Legacy output, fix bits 31 (Enhanced) | **byte-identical**: 58 + 64 + 82 |
| Hulkamania pre-2.0 taunts, fix bits 47 (used by the 2.0.1 repair) | **byte-identical**: 82 |
| V3 vs legacy, both profiles: exact rows lost | **0** |
| V3: derived exact rows moved to another byte-identical move | 3 (SN), 0 (ECW), 14 (Hulkamania), all because the parent became exact |
| V3: target move IDs not in No Mercy's move table | 0 |
| V3: every packed moveset round-trips through the stock packer | yes (the converter fails otherwise; 0 new errors, Sherri fails as before) |
| V3: polish items (Sid's Edit Mode carrier, Cactus Jack's taunts, Spinebuster, Arm Dragon Screw, Typhoon) | kept. Sid's Jackknife now plays on 1570 directly; Cactus Jack's taunts became native exact 14240. |
| V3: stance, entry, CPU secondary/primary picks, relations | identical to legacy in all records, both profiles |
| V3: taunt threshold calibration | 436 taunt files, 37,865 non-zero pairs; threshold 75 = 99.74th percentile |
| Converter cross-compiled for Windows (llvm-mingw, `-Wall`) | Build verified; warnings only from the bundled JSON header |
| `movelog_check.py --selftest` | passed (synthetic log lines) |
| Monday Night Raw | not run: ROM unavailable; V3 disabled for it |
| Windows CI, packaged executable, GUI | not run in Phase 2 (no product change is active; planned for Phase 4) |

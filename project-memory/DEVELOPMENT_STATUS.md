# Development status

Last updated: 2026-12-13. Branch `claude/nice-galileo-hjfu67`, based on `feature/ecw-house-party-sk-v1-2-roster` (67828f5).

## Status vocabulary

| Label | Meaning |
| --- | --- |
| Source verified | Read from the real code or ROM with a tool |
| Implemented | Code exists in the repository |
| Build verified | Compiled; not run |
| User tested | The user ran it on Windows |
| In-game verified | Observed working in the game |
| Experimental | Research or staging only |
| Partially supported | Works with documented gaps |
| Planned | Agreed, not started |
| Blocked | Needs a named missing piece |
| Unknown | Not established |

## Baseline

- Game: Ultimate No Mercy v0.87.0, upstream tag `v0.87.0` = `7d2809d`. Target ROM: WWF No Mercy (USA) (Rev 1).
- Importer baseline: `feature/ecw-house-party-sk-v1-2-roster` @ `67828f5`.
  - It is 13 commits ahead of `main` and 0 behind (merge-base `e070b87`).
- Last released importer: `ecw-house-party-sk-v1.2-67828f5bef2f` (see RELEASE_HISTORY).

## Feature matrix

| Feature | Status | Evidence |
| --- | --- | --- |
| Standalone Windows importer GUI (`Ultimate No Mercy Importer.exe`) | In-game verified via imports (earlier reports) | `importer_window.cpp`; reports/ |
| ROM recognition (exact fingerprints, z64/v64/n64) | Source verified + CI tested | `ri_roms.cpp`, test scripts |
| Saturday Night USA v1.0 import (58) | In-game verified per reports (Wine headless) | `reports/`, `importer-research/DEVELOPMENT_STATUS.md` |
| Monday Night Raw 1.1 import (67) | In-game verified per reports (Wine headless) | `reports/monday-night-raw-1.1/` |
| ECW House Party SK v1.2 import (64) | In-game verified per reports (Wine headless) | `reports/ecw-house-party-sk-v1-2/` |
| Original ROM Accurate / Enhanced Wrestler Authenticity profiles | Implemented; used in earlier reports | `roster_import.cpp`, `docs/ECW_HOUSE_PARTY.md` |
| Combined polish preview/apply | In-game verified per reports | `roster_polish.cpp`, `reports/combined-polish-v2/` |
| Persistent source IDs, already-imported detection | Implemented | `read_roster`, `conversion.json` |
| Select page group append with backup | Implemented; tested in reports | `add_select_pages` |
| Portable Windows x64 ZIP via Actions | Build verified (releases exist; Hulkamania run 49142129156 success) | `windows-x64.yml` |
| **Hulkamania 64 Beta 2: ROM fingerprint profile** | Source verified (real ROM) | `hulkamania_rom.cpp`, ROM_ANALYSIS.md |
| **Hulkamania: wrestler catalog (82 named of 217)** | Source verified | `hulkamania-scan` |
| **Hulkamania: arena catalog (16)** | Source verified (names); components Blocked | ROM_ANALYSIS.md §6 |
| **Hulkamania: GUI tabs, search, filters, selection preservation, ROM browse** | Implemented, Build verified | `importer_window.cpp` |
| **Import review before writing; per-import JSON/TXT reports** | Implemented, Build verified | `review_import`, `save_import_report` |
| **Explicit-selection-only sources (no bulk import of Hulkamania)** | Implemented, Build verified | `import_game` |
| **Hulkamania: moveset conversion** | Experimental (81/82 in staging pilot) | `hulkamania-pilot` |
| **Hulkamania: model, face, textures, costumes, portraits** | Blocked (Expansion Pak hooks) | ROM_ANALYSIS.md §4, §7 |
| **Hulkamania: arena conversion** | Blocked | ROM_ANALYSIS.md §6 |
| **Hulkamania: wrestler/arena installation** | Blocked (deliberately refused; no placeholders) | `HulkamaniaSource::write` |
| GUI rollback of a finished import session | Planned | — |
| Windows run of the new GUI | User tested 2026-12-22: arena-only selection gave a report and wrote nothing; existing ECW content unaffected | TEST_HISTORY |
| In-game test of Hulkamania content | Not possible yet | — |

## Acceptance criteria of the Hulkamania task (handover section 27, 22 items)

| # | Criterion | State |
| --- | --- | --- |
| 1 | ECW baseline preserved | Met (branch from 67828f5) |
| 2 | Previous importer sources unbroken | Source unchanged; CI scripts; real-installation regression Pending |
| 3 | Hulkamania Beta 2 recognised from the real ROM | Met (Source verified) |
| 4 | Wrestlers listed from real ROM data | Met |
| 5 | Arenas listed from real ROM data | Met (names) |
| 6 | Wrestlers selectable individually | Met (GUI; Windows run pending) |
| 7 | Arenas selectable individually | Met (GUI; Windows run pending) |
| 8 | Import wrestlers only | Not met: Blocked (no real models) |
| 9 | Import arenas only | Not met: Blocked |
| 10 | Mixed import | Flow implemented; nothing installable: Blocked |
| 11 | Unselected content not registered | Met (nothing is registered; bulk skip) |
| 12 | Existing wrestlers/arenas preserved | Met (no writes; CI checks) |
| 13 | Duplicate import prevented | Implemented (installed detection); not exercisable for Hulkamania yet |
| 14 | User edits preserved | Met (no writes) |
| 15 | Failed import causes no data loss | Existing staging + Hulkamania refuses before writing |
| 16 | Reports reflect the real state | Met (unsupported status, notes) |
| 17 | Model and moveset compatibility verified | Partial: moveset pilot only; model Blocked |
| 18 | Real arena scope stated | Met (Unsupported Arena for all 16, with reasons) |
| 19 | Windows x64 portable importer | Met: Build verified. Prerelease `hulkamania64-beta2-importer-b519d8744417`. Windows run pending. |
| 20 | No dev tools for the user | Met |
| 21 | Project memory updated | Met |
| 22 | Real vs pending tests separated | Met (TEST_HISTORY) |

The task is **not complete**: criteria 8–10 and 17 are blocked by the Expansion Pak hook reconstruction.

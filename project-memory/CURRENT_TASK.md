# Current task

**Universal Moveset & Taunt Accuracy Overhaul** (2026-12-24, branch `feature/universal-moveset-taunt-overhaul`,
based on 46cb6af). Target release: "Ultimate No Mercy Importer 3.0 — Universal Moveset & Taunt Overhaul".

| Phase | Status |
| --- | --- |
| 1. Read-only audit: ROM availability, No Mercy move index, per-slot audit of SN 58 / ECW 64 / Hulkamania 79, runtime carrier trace, reports | **Done** (Source verified; `reports/universal-moveset-audit/`) |
| Monday Night Raw audit | **Blocked**: the MNR 1.1 ROM (SHA-256 `89bb8a56…89db`) is not in the private repository |
| Why own animations show their carrier (e.g. "Angle 01") in the user's game | **Unknown**: needs `NoMercyRecompiled.log` `[moves]` lines from the user |
| 2. Mapping implementation (Tier A protection, closest compatible carriers, native taunts for SN/ECW, Arm dragon screw child) | **Implemented** (b779b19, `WM_HACK_MOVESET_V3`, off by default), Source verified on real ROMs; `reports/universal-moveset-audit/PHASE2_MAPPING_RESULTS.md`. User approved the approach 2026-12-24 with 12 safeguards. |
| 3. Repair integration ("Moveset ve Taunt Denetimi / Onarımı"), V3 for fresh imports | Planned (next) |
| 4. Windows validation and 3.0 delivery | Planned |

Hulkamania importer 2.0.1: **User tested and approved** (2026-12-24 report). After applying the preview, the corrections
appeared in game. The user repaired the remaining Hulkamania wrestlers and confirmed that the skin and appearance problems
are resolved. Individual moves are not gameplay-verified one by one.

---

**Hulkamania Importer 2.0.1 — Windows repair crash hotfix** (2026-12-23)

The user's physical Windows acceptance test of importer 2.0 **FAILED**: the repair button closed the importer silently
after the scan, and nothing changed in the game.

| Item | Status |
| --- | --- |
| Root cause | Source verified: `show_preview()` → `packs[].at("profile")`, a field missing from the repair report → uncaught exception in the window procedure → `std::terminate`. Reproduced with 2.0's reads on a real 2.0 report. |
| Could 2.0 have changed files? | No. The preview writes only to `%TEMP%`; the apply never ran. |
| Fix, diagnostics, progress, cancel, masking notes, hash report | Implemented (see DEVELOPMENT_HISTORY 2026-12-23) |
| Linux tests | 27/27 real ROM, 72/72 synthetic (shim, not Windows) |
| Windows-native tests (packaged exe, window automation) | Build verified, CI run 51404091705: repair 72/72, window 14/14, WndProc evidence confirmed |
| Release | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-288c65b0118f |
| Physical Windows repair + in-game check | **User tested, approved** (reported 2026-12-24) |

Feature work is suspended:

- no Universal Wrestler Accuracy Audit;
- no arena, music or Titantron work.

Keep the 2.0 skin and taunt corrections unchanged.

---

**Hulkamania 64 Beta 2 — Wrestler Accuracy & Arena Overhaul (importer 2.0)** (2026-12-22/23). Its parent task, the
selective importer, is below.

| Phase | Status |
| --- | --- |
| A Appearance audit (79 wrestlers, 316 attires) | Done, Asset-verified: `reports/hulkamania64-beta2/WRESTLER_APPEARANCE_AUDIT.md` |
| B Skin root cause and fix | Source verified (boot flag 0x8004A050); Implemented; Asset-verified |
| C Taunts | Implemented: native exact/closest; 0 manual needed; `TAUNT_MAPPING_AUDIT.md` |
| D Arenas | Blocked, evidence in `ARENA_EXTRACTION_REPORT.md`; GUI notes say "oyuna eklenmez" |
| E Existing-install repair | Implemented; 27/27 scenarios (Linux shim); Build verified |
| F Capacity | Source verified: nothing silently dropped with "append"; no change |
| G Tests, reports, release | Done: CI run 51204516192 success; prerelease `hulkamania64-beta2-importer-eba7d232626c` |

Awaiting the user's physical Windows gameplay validation (checklist in docs/HULKAMANIA_64_BETA2.md). Do not start the
Universal Wrestler Accuracy Audit (ROADMAP) until asked.

---

**Hulkamania 64 - Beta 2 Release: selective wrestler and arena importer**

| Field | Value |
| --- | --- |
| Started | 2026-12-13 |
| Branch | `claude/nice-galileo-hjfu67` (suggested name: `feature/hulkamania64-beta2-selective-importer`; the session branch is used because the cloud session may push only there) |
| Base | `feature/ecw-house-party-sk-v1-2-roster` @ 67828f5 |
| Pull request | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/3 (open, not merged) |
| Source ROM | private release `hulkamania64-beta2`, asset `Hulkamania.64.-.Beta.2.Release.z64` |

## Phase status

| Phase | Status |
| --- | --- |
| 0 Repository audit and project memory | Done |
| 1 ROM analysis | Done for fingerprint, file tables, roster and arena names. Expansion Pak image: Source verified (15 copies, 2026-12-22). Arena venue tables: open. |
| 2 Adapter and GUI | Implemented, Build verified. Windows run pending. |
| 3 Wrestler pilot | Implemented 2026-12-22: 79/82 full wrestler folders in cloud staging (model, costumes, portraits, moveset). Not in-game verified. |
| 4 Arena pilot | Blocked |
| 5 Selective multi-import | Wrestlers: Implemented, Build verified (79 importable, 3 unsupported). Arenas: refused (catalog only). |
| 6 Windows build and release | Build verified. Latest prerelease https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-0e96970ad2f3 (CI run 51077378905) |

## Next steps (in order)

1. Done 2026-12-22: the user ran the CI package (arena-only selection, nothing installed, ECW unaffected). Remaining: a wrestler-selection run and a fresh earlier-source import. Originally: the user runs the CI package on Windows. Check:
   - the scan works;
   - the tabs, filters and review appear;
   - the earlier sources still list and import.
2. Done 2026-12-22: Expansion Pak image rebuilt from its copy loops (`EXPANSION_COPIES`), runtime file routes
   emulated, `WmHackSource::capture` uses the runtime roster 0x80400000 and costume workspace 0x80450000 for
   Hulkamania; 79/82 wrestlers convert; `importable=true` for those 79.
3. **Next:** the user imports 1–3 Hulkamania wrestlers with the new CI package and tests them in game (select screen,
   appearance and costumes, match, moves, Edit Mode). Report back.
4. Entrance music for Hulkamania (music bank unknown); Road Warrior Animal / Brian Blair (0x8045FF80 state); Sherri
   stance 6.
5. Resolve the arena tables for slots 2–6 against WrestleMania 2000. Then decide the compatibility level.
6. Add GUI rollback for a finished import session.

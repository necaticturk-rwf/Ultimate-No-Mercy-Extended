# Known issues

Status labels as in CLAUDE.md. Mark an issue resolved with date and commit instead of deleting it.

## Universal moveset audit (2026-12-24)

| Issue | Status | Detail |
| --- | --- | --- |
| Saturday Night and ECW taunts on generic carriers ("Angle 01" in 194 SN / 22 ECW taunt slots) | Fixed in V3 (Implemented b779b19, off until Phase 3): SN 194 → 0, ECW 22 → 8 (review rows below the 75 threshold) | The 2.0 native-taunt path is gated to Hulkamania. `reports/universal-moveset-audit/TAUNT_MAPPING_AUDIT.md`. |
| Own-animation carriers are the first legal stock move, not the closest (e.g. Sleeper hold on Blue Thunder Pin) | Improved in V3 (Implemented b779b19): 726 / 434 / 842 carriers closer; 171 SN + 242 Hulkamania missed exact matches found; 70 / 32 / 85 finisher carriers remain low confidence | Affects 3,013 SN / 2,285 ECW / 3,876 Hulkamania primary slots whenever own animations do not run, and always in Edit Mode. |
| Own animations not playing in the user's game | Unknown | Static trace shows support; three logged failure modes. Needs `NoMercyRecompiled.log`. `RUNTIME_CARRIER_INVESTIGATION.md`. |
| Monday Night Raw audit | Blocked | MNR 1.1 ROM not in the private repository. |
| Hulkamania "Arm dragon screw" child (342) unresolved in 28 derived slots; 68 Hulkamania taunt/entrance slots empty | V3: 25 of 28 resolved; the empty taunt slots have no source animation in the ROM table, kept empty (no evidence) | `UNRESOLVED_MOVE_REVIEW.md`. |

## Hulkamania 64 Beta 2 (2026-12-13)

| Issue | Status | Detail |
| --- | --- | --- |
| **Importer 2.0 closes silently on "Mevcut Güreşçileri Onar / Güncelle"** (user's Windows test, 2026-12-23: FAILED) | **Resolved** in 2.0.1 (User tested, approved 2026-12-24) | Root cause: the repair report lacked `packs[].profile`; `show_preview()` used `at()` inside the window procedure, the exception was uncaught and the process ended. No file was changed. `%TEMP%\unm-hulkamania-repair-*` folders may be left behind by the crash; they are safe to delete. `reports/hulkamania64-beta2/REPAIR_CRASH_2_0_1.md`. |
| Dark-skinned wrestlers imported light; attires mixing skin sets (JYD, Atlas, Rocky, Adonis and 231 attires in all) | **Resolved 2026-12-22** for new imports (importer 2.0) | Boot flag 0x8004A050 not set in the rebuilt RAM image. Fixed in `ram_image()`. Asset-verified; awaiting in-game test. Existing installs: the 2.0 repair button crashed (above); use 2.0.1. |
| Many wrestlers show Kurt Angle's kneeling taunt | **Resolved 2026-12-22** (importer 2.0) | Source animations on carrier 14160 "Angle 01" (272 slots). Now native exact/closest. Why the own animations did not play in the user's install: **Unknown** (likely the mod's move-library check, `movex.c` `lib_ok()`); affects own animations of every adapter. Needs the game log `[moves]` lines. |
| Selected arenas do not appear in game | By design / Blocked | No arena converter exists; the GUI note now says "Bu sürümde oyuna EKLENMEZ". |
| Old own taunt animations left in `moves/` after repair | By design | Unreferenced and harmless; not deleted (no deletion without approval). |
| Wrestler install not possible | **Resolved 2026-12-22** (commit: see DEVELOPMENT_HISTORY) for 79/82 | Expansion Pak image rebuilt; the earlier statement that only 0x8041F408 was known (and its ROM 0x325C1D0 mapping) is superseded. Not in-game verified. |
| Road Warrior Animal (0x0106), Brian Blair (0x0D0D) | Blocked | Match loader hook 0x80019020 → `jal 0x8045F190` (body 0x8045FF80) returns an index outside RAM for these two. Listed as unsupported. |
| Hulkamania entrance music | Open | "no music bank known for hulkamania64_beta2": folders keep stock music 0, report shows `music_status: failed`, wrestler is `partial`. |
| Hulkamania entrance video | Unknown | 50 records have a video slot but no source frame list; 29 have no video. |
| Arena install not possible | Blocked (re-confirmed 2026-12-22, `reports/hulkamania64-beta2/ARENA_EXTRACTION_REPORT.md`) | Venue geometry, texture, collision and camera references are not resolved. 11 of the 16 arenas depend on runtime data. |
| Sherri moveset | Blocked | Source stance 6 has no verified mapping. The pilot fails with "unexpected stance 6". |
| 361 table files do not decode with the AKI rule | Unknown | Examples: files 48–56 and 513–927 in runs. They are reported, not guessed. |
| 33 expansion records have runtime-only names/looks | Unknown | Not listed in the catalog. |
| 84 expansion placeholders, 16 ORIGINAL edit slots, 2 dummies | By design | Excluded from the catalog. |
| Runtime roster entries 0–0x4B | Inferred | Assumed to equal the static WrestleMania 2000 table. The writer code at 0x8043E6BC is not reconstructed. |
| Arena preview images | Not available | The GUI shows "Önizleme yok". No fake previews. |
| GUI rollback of a completed import session | Planned (the Hulkamania repair itself can be rolled back with "Son rötuşu geri al", 2026-12-22) | Staging and atomic publish protect failed imports. Undoing a finished import is not in the GUI yet. Hulkamania wrestler folders can be removed by hand (`wrestlers/Other/Hulkamania 64/hulkamania64_beta2_*`). |
| Windows runtime test of the new GUI | Pending | Cross-compiled in the cloud. CI build result is in TEST_HISTORY. Not run on Windows by the user. |
| Report `test_status` text | **Resolved 2026-12-22** (says "nothing was converted or installed by this run" when no wrestler converted) | The report says "conversion verified by the importer's own checks" even when every item is `unsupported` and nothing was converted. It should say that nothing was converted. Found in the user's 2026-12-22 report. |
| Disk usage estimate | Estimate | Average of existing imported folders. |

## Earlier sources (from previous reports; not re-verified in this session)

- **ECW House Party, Shane Douglas.**
  - `wrestler.json` has name `"Franchise" Shane Douglas` and short_name `Douglas`.
  - Reported problems: the name did not fit the select screen, and the user could not find him in Edit Mode.
  - **Unknown** whether resolved. Needs a user test.
- **Stock Edit Mode.**
  - Some imported moves play in matches from `moves.json` and `own:` animations, but Edit Mode shows a stock carrier move or an empty slot.
  - Saving an editable CAW copy does not copy source animations.
  - Edit Mode save/reload was not verified for imported wrestlers.
- **Select pages.**
  - The stock EXE packs the first 32 named pages with 9 entries each.
  - Overflow goes to `MORE` with `unlisted: append`; `unlisted: hide` can hide overflow.
  - Collection names longer than 15 characters are truncated.
- **Monday Night Raw.**
  - 537 primary slots and 484 derived slots are unmatched.
  - Source stances 3/5 fall back to stance 0.
  - Video slots have no frame lists.
  - Escort relations are reported only.
  - See `reports/monday-night-raw-1.1/KNOWN_ISSUES.md`.
- **ECW.**
  - Gaps: 448 shared internal engine entries, 52 normal Irish whip inputs and one HOS record.
  - Valet auto-escort is not verified.
  - See `reports/ecw-house-party-sk-v1-2/SUMMARY.md`.
- **Saturday Night.**
  - 455 occupied entries in eight source slots do not fit the stock layout.
  - Battle Royal preset and Edit Mode save/reload are unverified.
- **Unverified game modes.**
  - Separate Battle Royal, belt change in Championship, and full Edit Mode save/reload remain unverified for imported content.
- **Wrestler count.** The user's 189 imported wrestlers (58 SN + 67 MNR + 64 ECW) exist on the user's installation. They are not stored in the repository and were not re-tested in this session.

# Development history

Newest first. Each entry has: date, branch, commit, change, files, tests, open issues, last working version, release,
next task. Earlier work (before 2026-12-13) was done with other assistants. Those entries are reconstructed from the
commit history and the repository reports.

Branch names from the handover:

- feature/saturday-night-pillman
- feature/saturday-night-roster
- feature/monday-night-raw-roster
- delivery/monday-night-raw-wrestler-database
- feature/combined-mnr-sn-polish-v2
- feature/ecw-house-party-sk-v1-2-roster

On 2026-12-13 the remote held only `main`, `feature/ecw-house-party-sk-v1-2-roster` and the session branch. The commits
of the other branches are all contained in the ECW branch history.

---

## 2026-12-24 — Universal moveset & taunt overhaul, Phase 2 (mapping implementation)

- **Date:** 2026-12-24
- **Branch:** `feature/universal-moveset-taunt-overhaul`
- **Commit:** b779b19 (code); reports and memory in the follow-up commit (see `git log`)
- **What changed:**
  - `WM_HACK_MOVESET_V3` (off by default): native exact/closest taunts for SN and ECW (threshold 75, calibrated);
  - closest compatible carriers with Tier A protection, submission guard, name/technique tie-break, keep margin and
    weak-change guard;
  - native reversal children for all sources; review candidates for empty taunt slots; ECW label fix;
  - `taunt_calibration()`;
  - developer tools `conv_dump.cpp`, `moveset_regression.py`, `movelog_check.py`;
  - reports `PHASE2_MAPPING_RESULTS.md` plus Phase 2 sections; data `phase2_changes.csv`, `phase2_summary.json`.
- **Files:** `ri_wmmoves.cpp`, `ri_saturdaynight.h`, `tools/romimport/audit/*`, `reports/universal-moveset-audit/*`,
  project-memory.
- **Tests:** legacy byte-identical; 0 exact rows lost; Windows cross-compile (TEST_HISTORY).
- **Open issues:**
  - MNR ROM missing (V3 disabled for MNR);
  - the own-animation runtime state is Unknown (log needed);
  - 15 ECW taunt review rows;
  - 187 low-confidence finisher carriers.
- **Last working version:** importer 2.0.1 (288c65b), user-approved.
- **Release link:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-288c65b0118f
- **Next task:** Phase 3, repair integration: "Moveset ve Taunt Denetimi / Onarımı", V3 for fresh imports, three-way
  merge against the legacy outputs.

## 2026-12-24 — Universal moveset & taunt audit, Phase 1 (read-only)

- **Date:** 2026-12-24
- **Branch:** `feature/universal-moveset-taunt-overhaul` (from 46cb6af)
- **Commit:** 9c2189f
- **What changed:**
  - recorded the user's approval of importer 2.0.1;
  - new read-only `WmHackMoveConverter::move_index()`;
  - new audit tool `tools/romimport/audit/moveset_audit.py`;
  - Phase 1 reports and per-slot CSVs.
- **Files:** `exe/WWFNoMercyRecomp/src/romimport/ri_saturdaynight.h`, `ri_wmmoves.cpp`, `tools/romimport/audit/`,
  `reports/universal-moveset-audit/`, project-memory, CLAUDE.md.
- **Findings:**
  - exact matches: 4,437 SN / 6,255 ECW / 6,185 Hulkamania primary slots;
  - own animation on a carrier: 3,013 / 2,285 / 3,876;
  - unresolved: 454 / 501 / 700, mostly structural;
  - "Angle 01" is the carrier of 194 SN taunt slots;
  - carriers are the first legal stock move, not the closest;
  - own-animation runtime state in the user's game: Unknown.
- **Tests:** Linux, real ROMs (see TEST_HISTORY). No Windows build.
- **Open issues:** MNR ROM missing; game log needed; Phase 2 approach awaits the user's review.
- **Last working version:** importer 2.0.1 (288c65b), user-approved.
- **Release link:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-288c65b0118f
- **Next task:** Phase 2 mapping implementation after the user's review.

## 2026-12-23 — Importer 2.0.1: Windows repair crash hotfix

- **Branch:** `claude/nice-galileo-hjfu67`.
- **Commits:** 9f9f7ce (hotfix), 2191bb1 (build define fix), 288c65b (window test through Win32 messages); memory follow-up after them.
- **Trigger:** the user's physical Windows test of 2.0 **FAILED**:
  - the repair button ran for a while and the importer closed;
  - no preview, no message, no log;
  - skin tones and taunts in the game were unchanged.
- **Root cause (Source verified; reproduced with 2.0's reads on a real 2.0 report):**
  - the repair report's `packs` row lacked `profile`;
  - `show_preview()` read it with `at()` inside the window procedure;
  - the `out_of_range` exception escaped `DispatchMessageW` and `wWinMain`, so `std::terminate` ended the process
    silently.
- **Change:**
  - `preview_text.*` (new): preview and result text with no throwing reads; used by the window and `ri_cli preview-text`.
  - `diagnostics.*` (new):
    - one log per repair attempt in `import-reports/diagnostics`, flushed per line;
    - crash handlers (SEH filter, `std::terminate`) and a Turkish message;
    - UTF-8 argv.
  - `importer_window.cpp`:
    - exception guard in `dispatch()`, `catch (...)` in the workers;
    - repair progress (n/total, name, phase, %) and a stop button for the scan;
    - diagnostics hooks, a success/failure message box, version 2.0.1 in the title.
  - `roster_polish.cpp`:
    - `RepairHooks` (progress, cancel, test fixture); `profile` in `packs`;
    - `file_changes` with installed and corrected SHA-256; override/hd.bin masking notes;
    - `slot_at`/`record_at` instead of `const operator[]`;
    - test-only fault hooks `UNM_IMPORTER_TEST_FAIL_AFTER_FILES` / `UNM_IMPORTER_TEST_EXIT_AFTER_FILES`;
    - apply logging.
  - `repair_selftest.*` (new): synthetic installation for tests (filler bytes only).
  - `ri_cli.cpp`:
    - `hulkamania-repair-fixture`, `preview-text`, `--fixture`;
    - UTF-8 paths for every `fs::u8path`.
  - CI: `test_repair_windows.ps1`, `test_wndproc_exception.ps1` and `test_importer_gui.ps1` (window automation) run on the
    packaged importer before upload and release.
- **Files:**
  - `tools/romimport/native/{diagnostics,preview_text,repair_selftest}.{h,cpp}`;
  - `importer_window.cpp`, `roster_polish.cpp`, `roster_import.{h,cpp}`, `ri_cli.cpp`, `build_ri.ps1`;
  - the three new `test_*.ps1`;
  - `.github/workflows/windows-x64.yml`;
  - `docs/HULKAMANIA_64_BETA2.md`, `CHANGELOG.md`;
  - `reports/hulkamania64-beta2/REPAIR_CRASH_2_0_1.md` (new), plus `EXISTING_INSTALLATION_REPAIR.md` and
    `REGRESSION_TEST_REPORT.md` (appended).
- **Tests:**
  - Linux shim: 27/27 real-ROM scenarios, 72/72 synthetic-installation checks.
  - PowerShell Windows test against a Linux stand-in: 69/72; the 3 failures are Windows-only.
  - Real ROM, four reported wrestlers: repair hashes equal a fresh 2.0 import.
  - Windows runner (run 51404091705): repair 72/72, window 14/14, WndProc evidence confirmed (unguarded 0xC0000409).
- **Open issues:**
  - physical Windows repair test and in-game verification by the user;
  - arenas still Blocked;
  - own-animation playback question (KNOWN_ISSUES).
- **Last working version:** importer `ecw-house-party-sk-v1.2-67828f5bef2f` for SN/MNR/ECW. Hulkamania import:
  0e96970/eba7d23 (User tested, import only). The 2.0 repair FAILED.
- **Release:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-288c65b0118f (CI https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/51404091705).
- **Next task:** the user runs the 2.0.1 repair (steps in docs/HULKAMANIA_64_BETA2.md, "2.0.1 ile onarım testi") and
  shares the diagnostics logs if anything fails.

## 2026-12-22/23 — Hulkamania accuracy overhaul: skin tones, taunts, existing-install repair (importer 2.0)

- **Branch:** `claude/nice-galileo-hjfu67`.
- **Commit:** eba7d23 (memory follow-up commit after it).
- **Trigger:** the user's in-game test of 34 imported Hulkamania wrestlers:
  - JYD, Tony Atlas and Rocky Johnson appeared white;
  - Adrian Adonis had mixed skin across attires;
  - many wrestlers showed Kurt Angle's kneeling taunt;
  - the 2 selected arenas did not appear.
- **Change:**
  - `hulkamania_rom.*`: `ram_image()` sets the boot flag word 0x8004A050 = 1. Root cause of the skin, hair, face and
    hand faults (unpacker skipped the base-7 decoder). `set_legacy_image()` reproduces the earlier image for the
    repair only.
  - `ri_wmmoves.cpp`, `ri_saturdaynight.h`: Hulkamania taunt slots 227–235 pick native No Mercy animations first: exact,
    then closest motion (`taunt_motion_similarity`). `WM_HACK_LEGACY_TAUNTS` (32) reproduces the earlier choice.
  - `saturday_night_model.cpp`: `hulkamania_beta2_writer(..., legacy)`, `set_extra_fixes`.
  - `roster_polish.cpp`: `preview_hulkamania_repair` is a three-way merge (installed / earlier-build regeneration /
    this build) over:
    - the model folder;
    - the portraits;
    - moves.json slots 227–235;
    - wrestler.json `moveset`.
    It reuses the polish transaction (journal kind `hulkamania_repair`, deletions supported, rollback via
    "Son rötuşu geri al").
  - `importer_window.cpp`: button "Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle" with a conflict overwrite
    prompt (default keep).
  - `ri_cli.cpp`: `hulkamania-repair-preview` / `hulkamania-repair-apply`; `hulkamania-pilot --legacy`.
  - `hulkamania_source.cpp`: arena notes say "Bu sürümde oyuna EKLENMEZ"; new `hulkamania_beta2_image`.
  - `test_hulkamania.ps1`: the repair is refused without the verified ROM and writes nothing.
  - Reports `reports/hulkamania64-beta2/*` (6 files); docs/HULKAMANIA_64_BETA2.md (Turkish repair guide and test
    checklist); CHANGELOG; ROADMAP (Universal Wrestler Accuracy Audit, Planned).
- **Test results:**
  - 316/316 attires audited, 231 corrected; skin sets consistent per wrestler.
  - Taunts: 444 exact + 235 closest, Angle 01 272 → 0.
  - Repair scenarios 27/27 (Linux, POSIX shim).
  - SN 116 and ECW 128 conversions byte-identical to HEAD.
  - Cross-compile OK. CI: see TEST_HISTORY.
  - Not in game.
- **Open issues:**
  - arenas Blocked;
  - MNR regression not run (no ROM);
  - Windows GUI flow untested (Wine broken here);
  - the own-move library check in the user's install is Unknown.
- **Last working version:** prerelease `hulkamania64-beta2-importer-0e96970ad2f3` (user tested in game, with the
  appearance and taunt faults above).
- **Release link:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-eba7d232626c (CI run 51204516192 success; ZIP SHA-256 349f620184a84f8a8805ebf485b1db3db512b317bc5616b3b2f2c8834c79490e).
- **Next task:** the user runs the repair on the 34 installed wrestlers and runs the in-game checklist
  (docs/HULKAMANIA_64_BETA2.md). After that: the Universal Wrestler Accuracy Audit (ROADMAP).

## 2026-12-22 — Hulkamania Expansion Pak image and wrestler import

- **Branch:** `claude/nice-galileo-hjfu67`.
- **Commit:** 0e96970.
- **Change:**
  - `hulkamania_rom.*`: the Expansion Pak RAM image is rebuilt from 15 copy loops and DMA calls found in the hack
    (`EXPANSION_COPIES`; replaces `BOOT_COPIES`/`HOOK_BODIES`, whose 0x8041F408 ← ROM 0x325C1D0 mapping was wrong).
    Runtime file routes are resolved by emulating 0x80003DD4 with bounds checks (`runtime_descriptor`).
  - `saturday_night_model.cpp`: Hulkamania-only branches (RAM image, runtime roster 0x80400000, costumes 0x80450000,
    cartridge window, heap 0x80615000); `hulkamania_beta2_writer` factory. SN/MNR/ECW paths unchanged.
  - `hulkamania_source.cpp`: 79 wrestlers importable (`partial`), 3 unsupported with reasons; `write` delegates to the
    shared writer; `hulkamania-pilot` now writes a full staging folder.
  - `roster_import.cpp`: report `test_status` reflects whether anything was converted; Hulkamania uses the Original
    profile.
  - Workflow release title; docs/HULKAMANIA_64_BETA2.md; ROM_ANALYSIS.md §4, §7, §8.
- **Files:** the above plus `roster_import.h`, `project-memory/*`.
- **Test results:** see TEST_HISTORY 2026-12-22 (79/82 staging folders, cross-compile OK). Not run on Windows, not in
  game.
- **Open issues:** entrance music, 0x0106/0x0D0D, Sherri, arenas, GUI rollback.
- **Last working version:** prerelease `hulkamania64-beta2-importer-b519d8744417` (catalog only, user tested).
- **Release link:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-0e96970ad2f3 (CI run 51077378905 success; ZIP SHA-256 c1bdc0f915b2d3bed583ccf48821d9fb1a189471c37429eef78994db5f303351).
- **Next task:** user imports 1–3 Hulkamania wrestlers and tests them in game.

## 2026-12-22 — User test of the Hulkamania catalog prerelease

- **Branch:** `claude/nice-galileo-hjfu67`. Tested build b519d87, prerelease `hulkamania64-beta2-importer-b519d8744417`.
- **Commit:** memory-only update (this entry).
- **Change:** none in code. The user test result was recorded.
- **Files:** `project-memory/*`.
- **Test results:** User tested on Windows.
  - Two arenas were selected and reported as `unsupported`. Nothing was added to the game.
  - The existing ECW content and the installation behaved as before.
- **Open issues:**
  - The report's `test_status` wording is misleading when nothing was converted (see KNOWN_ISSUES).
  - Install is still Blocked.
- **Last working version:** importer prerelease b519d8744417. The ECW release is still the last full-install release.
- **Release link:** https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-b519d8744417
- **Next task:** reconstruct the Expansion Pak hook 0x800F6460 → 0x8041E9D0 (CURRENT_TASK step 2).

## 2026-12-13 — Hulkamania 64 Beta 2 selective catalog (preview)

- **Branch:** `claude/nice-galileo-hjfu67`, based on `feature/ecw-house-party-sk-v1-2-roster` @ 67828f5.
- **Commit:** `b519d87` (b519d8744417). Pull request: https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/3 (base `feature/ecw-house-party-sk-v1-2-roster`, not merged).
- **Change:**
  - Analysed the real Hulkamania 64 Beta 2 ROM.
  - Added the versioned adapter.
  - Added Wrestlers/Arenas tabs, search, filters, selection preservation, ROM browse, import review, per-import reports
    and explicit-only sources.
  - Added the CLI commands `hulkamania-scan` and `hulkamania-pilot`.
  - Added a ROM-free CI test and the CI package/release naming.
  - Added docs and project memory.
- **Files:**
  - `exe/WWFNoMercyRecomp/src/romimport/ri_roms.{h,cpp}`
  - `tools/romimport/native/{hulkamania_rom.h,hulkamania_rom.cpp,hulkamania_source.cpp,test_hulkamania.ps1}` (new)
  - `tools/romimport/native/{roster_import.h,roster_import.cpp,ri_cli.cpp,importer_window.cpp,build_ri.ps1}`
  - `.github/workflows/windows-x64.yml`
  - `docs/HULKAMANIA_64_BETA2.md`, `importer-research/hulkamania-beta2/ROM_ANALYSIS.md`, `CHANGELOG.md`
  - `CLAUDE.md`, `project-memory/*`
- **Tests:**
  - Real-ROM catalog and moveset pilot in the cloud.
  - Windows CI run https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49142129156: success. Build and four ROM-free test scripts passed; the package was published.
  - Windows GUI user test pending. See TEST_HISTORY.
- **Open issues:** wrestler/arena install Blocked (Expansion Pak hooks); Sherri stance 6. See KNOWN_ISSUES.
- **Last working version:** importer release `ecw-house-party-sk-v1.2-67828f5bef2f`.
- **Release:** prerelease `hulkamania64-beta2-importer-b519d8744417`, https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-b519d8744417.
  - ZIP `Ultimate-No-Mercy-Importer-Hulkamania64-Beta2-Windows-x64.zip`, SHA-256 `1be114f0…26b2`.
  - It contains the importer, the CLI, docs and licences. No ROM data.
- **Next task:** CURRENT_TASK step 1–2.

## 2026-12-09 — ECW House Party SK v1.2 roster (67828f5, 374bcc8)

- **Branch:** `feature/ecw-house-party-sk-v1-2-roster`.
- **Change:**
  - `ecw_house_party_rom.*` adapter; 64 of 76 records installed with persistent IDs.
  - `ECW HOUSE PARTY` select group.
  - CI fix: an expected ROM rejection no longer fails the build (67828f5).
- **Tests:** `reports/ecw-house-party-sk-v1-2/SUMMARY.md` (stock EXE, Wine headless matches).
- **Release:** `ecw-house-party-sk-v1.2-67828f5bef2f`.

## 2026-12-09 — Combined MNR + Saturday Night polish v2 (fad86f4)

- **Branch:** `feature/combined-mnr-sn-polish-v2`.
- **Change:** a safe combined polish preview/apply for installed MNR and SN wrestlers, with backups. Irish whip special
  slots.
- **Tests:** `reports/combined-polish-v2/REGRESSION.md`.
- **Release:** `combined-polish-v2-fad86f4cfd66`.

## 2026-12-08 — Monday Night Raw 1.1 roster (bb1336e, c31b726)

- **Branch:** `feature/monday-night-raw-roster`; database delivery branch `delivery/monday-night-raw-wrestler-database`.
- **Change:** `monday_night_raw_rom.*`; 67/67 wrestlers; stock-game validation record (c31b726).
- **Tests:** `reports/monday-night-raw-1.1/`.

## 2026-12-08 — Saturday Night roster and polish (478e1a5, 671f30c, c69f2ee, a43be8a, 1679ae6)

- **Branch:** `feature/saturday-night-roster`.
- **Change:**
  - Portable Windows GUI importer; 58 named Saturday Night records.
  - Move polish with safe updates of installed wrestlers.
  - Arn Anderson's Irish whip special.
  - README.

## 2026-12-07/08 — Saturday Night Pillman pilot (14d036e, 769ace1, edb0ffa)

- **Branch:** `feature/saturday-night-pillman`.
- **Change:** preview, source model capture, Windows x64 workflow, Pillman pilot imported into stock 0.87.0.

## 2026-12-07 — AKI ROM importer research and handoff (e070b87)

- Research documents: `importer-research/` (Saturday Night, legacy VPW2 Freem experiments, CODEX_TASK.md).

## 2026-11-29 — Upstream Ultimate No Mercy 0.87.0 (7d2809d)

- Baseline game release.

## Separate tracks (not part of the importer)

- NMU Cutscene Lab: branches `nmu/cutscene-lab-research`, `nmu/cutscene-lab-phase2`.
- Release `nmu-cutscene-lab-phase2` (2026-12-11).
- Do not modify or merge this track during importer work.

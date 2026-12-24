# CLAUDE.md — Ultimate No Mercy Extended

This repository is the project's permanent memory. Read this file and the memory files below before doing anything.

## Mandatory at the start of every session

1. Read, in this order:
   - `project-memory/CURRENT_TASK.md`
   - `project-memory/DEVELOPMENT_STATUS.md`
   - `project-memory/USER_PREFERENCES.md`
   - `project-memory/KNOWN_ISSUES.md`
2. Read the other memory files when the task touches them:
   - ROM sources: `ROM_ADAPTERS.md`
   - design choices: `TECHNICAL_DECISIONS.md`
   - tests: `TEST_HISTORY.md`
   - packages: `RELEASE_HISTORY.md`
   - history: `DEVELOPMENT_HISTORY.md`
   - future work: `ROADMAP.md`
3. Check the real branch and commit (`git log`) before trusting a memory entry. Memory can lag behind the code.

## Mandatory after every significant change

Update `project-memory/` in the same branch:

- `DEVELOPMENT_HISTORY.md`: append one entry with all of these fields:
  - date
  - branch
  - commit SHA (or "pending" plus a follow-up commit)
  - what changed
  - files
  - test results
  - open issues
  - last working version
  - release link
  - next task
- `CURRENT_TASK.md`, `DEVELOPMENT_STATUS.md`, `KNOWN_ISSUES.md`, `TEST_HISTORY.md`: keep them current.
- `RELEASE_HISTORY.md`: update when a package is built.
- Never delete old research records. Mark them superseded instead.

## Status vocabulary (use exactly these labels)

| Label | Meaning |
| --- | --- |
| Source verified | read from the real code or real ROM with a tool |
| Implemented | code exists in the repository |
| Build verified | compiled (cross or CI); not run |
| User tested | the user ran it on their Windows installation |
| In-game verified | observed working inside the game |
| Experimental | works in research or staging only |
| Partially supported | works with documented gaps |
| Planned | agreed, not started |
| Blocked | cannot proceed without a named missing piece |
| Unknown | not established |

A successful compile is not an in-game test. Static analysis is not gameplay verification.

## Communication and rules (summary; full list in `project-memory/USER_PREFERENCES.md`)

- Talk to the user in **Turkish**. Code, identifiers and technical docs may be English.
- Target: **Windows x64 only**. Native recompilation (N64Recomp + N64ModernRuntime + RT64). No emulator in the product.
- The user installs nothing: no Git, Python, Visual Studio, CMake, Node.js.
  - Deliver double-clickable EXEs in portable ZIPs, built by GitHub Actions.
  - Normal use must need no terminal and no BAT file.
- Never commit ROMs or extracted game assets (models, textures, animations, audio). This repository is public.
  - Do not put them in public artifacts or release ZIPs.
  - Never write tokens, credentials or personal data anywhere.
- Protect user data:
  - saves, wrestler/arena folders, entrance music/videos, Story Mode files, settings and controls;
  - user-edited JSON (never overwrite it automatically);
  - original roster and CAW slots.
- Delete nothing without the user's approval.
- Never report placeholder models or movesets as a successful import. Never present unverified results as facts.
- Do not merge into `main` without the user's approval. Do not rewrite branch history.
- Keep the existing importer adapters working:
  - Saturday Night, Monday Night Raw, ECW House Party;
  - the Original ROM Accurate / Enhanced Wrestler Authenticity profiles;
  - the polish features.
- Extend `Ultimate No Mercy Importer.exe`. Do not rewrite or rename it. Do not build parallel importer engines.
- Out of scope unless asked:
  - NMU Cutscene Lab (`nmu/cutscene-lab-research`, `nmu/cutscene-lab-phase2`);
  - the separate Ultimate-VPW-Deluxe repository.
- Use the cloud usage budget efficiently. Avoid unnecessary or repeated builds, especially full game builds.

## Where things are

| Area | Path |
| --- | --- |
| Standalone importer (GUI, CLI, adapters) | `tools/romimport/native/` (`importer_window.cpp`, `ri_cli.cpp`, `roster_import.*`, `*_rom.*`, `build_ri.ps1`, `test_*.ps1`) |
| Shared ROM importer engine (also built into the game) | `exe/WWFNoMercyRecomp/src/romimport/` (`ri_roms`, `ri_core`, `ri_wm*`, `ri_saturdaynight`, `ri_mips`, ...) |
| Move/loadmap data used by the importer | `tools/romimport/loadmaps/` |
| Windows CI and packaging | `.github/workflows/windows-x64.yml`, `tools/ci/`, `tools/release/`, `docs/WINDOWS_CI.md` |
| User guides (Turkish) | `docs/SATURDAY_NIGHT.md`, `docs/MONDAY_NIGHT_RAW.md`, `docs/ECW_HOUSE_PARTY.md`, `docs/COMBINED_POLISH.md`, `docs/HULKAMANIA_64_BETA2.md` |
| Research | `importer-research/` (Saturday Night, legacy Freem, Hulkamania Beta 2) |
| Validation reports | `reports/` |
| Moveset audit and regression tools (developer) and results | `tools/romimport/audit/` (`moveset_audit.py`, `conv_dump.cpp`, `moveset_regression.py`, `movelog_check.py`), `reports/universal-moveset-audit/` |

## Building in a cloud session (no Windows here)

- The Windows build happens in GitHub Actions on a push to the configured branches.
- For a quick local check, a cloud session can cross-compile the importer:
  1. Download llvm-mingw from GitHub releases into the scratchpad.
  2. Compile the sources listed in `build_ri.ps1`.
  3. Pass the defines from `build_ri.ps1` with `-std=c++20`.
- Linux builds of the game are not wanted.
- Private ROM inputs live in the user's private data repository releases.
  - Download them only into a temporary scratch folder.
  - Never into this repository.

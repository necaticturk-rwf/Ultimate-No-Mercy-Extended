# Ultimate No Mercy Extended — Codex handoff

Date: 2026-12-07. Target: Ultimate No Mercy v0.87.0, Windows x64 native recompilation. Separate from Ultimate VPW Deluxe.

## Start here
1. Read `DEVELOPMENT_STATUS.md` and `CODEX_TASK.md`.
2. Inspect the upstream `v0.87.0` tag; create a feature branch from it (not an arbitrary later main revision). The tag exists and the core importer files were retrieved at that tag. Preserve upstream GPL-3.0 and applicable third-party licenses.
3. `saturday-night/` contains both previous diagnostics and the original metadata reports, consolidated without duplicate scripts. These are read-only research tools, not a runtime mod. Do not install them into the game folder.
4. `legacy-freem/` contains older source-only experimental VPW2 tools and historical notes, not an implementation requirement for the current milestone. Ignore their old end-user Python/BAT/emulator instructions; current end-user workflow must require none of those. No captured game assets or save states included. Do not use a reference wrestler moveset as a successful conversion.

## Reproduction (developer environment only)
From `saturday-night/`:
- `python probe.py <lawful SaturdayNight.z64> --out probe_new.json`
- `python map_pillman.py <lawful SaturdayNight.z64> <lawful NoMercyRev1> <lawful WM2000> --out mapping_new.json`

The first command was rerun on December 7 and the resulting JSON matched the archived report byte-for-byte. The source-only decode was also rerun: 292 slots, 50 ability fields, 84,362 instructions, 143 occupied move IDs matched the archived mapping. The complete three-ROM comparison is the archived test result; it was not rerun during this consolidation. No target packing, runtime model construction, EXE or in-game verification has been performed.

Only code, notes and numerical/name metadata are packaged. No ROM, model, texture, music, animation bytes, save, EXE, secret or proprietary extracted binary. Metadata is for research; do not imply permission to redistribute the source game's assets. Review licensing before public distribution. Use lawful local ROM input and synthetic CI fixtures. Do not upload generated game assets. Keep data access private and separate if explicitly authorized; do not add ROM-data tokens to public fork workflows.

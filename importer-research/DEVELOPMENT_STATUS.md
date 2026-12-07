# Development status — Ultimate No Mercy Extended

2026-12-07 — handoff, no repository edits made in this session.

## Baseline and references
- https://github.com/shadynightinteractive/ultimate-no-mercy ; release tag `v0.87.0` (confirmed via GitHub release and file queries). Exact release build provenance still needs Codex verification. Prior investigation used `main`; critical source files also retrieved at `v0.87.0`.
- `exe/WWFNoMercyRecomp/src/romimport/`: `ri_roms.cpp` fingerprints, file tables, LZSS and patch detection; `ri_wmroster.cpp` records; `ri_wmimport.cpp` model conversion, per-wrestler fixes and rig captures; `ri_wmmoves.cpp` source unpacking, candidate mapping, legal target slots and packing; `ri_wmport.cpp`, `ri_wmmesh.cpp`, `ri_wmmedia.cpp` model/media support. Inspect the actual Badd Blood path as a related WM2000 hack adapter, plus `src/main/arcade_firstrun.cpp` (relative to exe/WWFNoMercyRecomp) for startup integration.
- At `v0.87.0`, fetched blob SHA IDs: `ri_roms.cpp` 747444ba6ea3fc2d4a8b5997539468c1cfa6144a; `ri_wmroster.cpp` 0223c6e3c8ef1f41a4e0af2000813a58b265e6ca; `ri_wmimport.cpp` 2294a061b9c4cefe9ac816ef6708b2be00a97653; `ri_wmmoves.cpp` a4906345df3c96339f7eb56f18b15dc9dcf133dc. Root LICENSE GPL-3.0 text verified at tag. These are blob identifiers, not a release commit hash.
- Existing adapters: WM2000 USA, Revenge USA, Badd Blood, NM Plus V3, Revenge Redux; do not regress. No Mercy USA Rev 1 is target ROM. Inspect actual first-run and patch prerequisites, do not assume all variants work.

## Saturday Night Remastered USA v1.0
- Exact big-endian ROM 67,108,864 bytes; SHA1 `da9f80bbc2179267538cc46fffc29fd3da2b2ec8`; SHA256 `53e9f548a364da34c311a1e74b0ca775325d70ef76e23f22f6b1b161fe56063d`.
- Primary table `0x03E00000`, 10,360 boundaries, 10,359 positive ranges, data base `0x144AA0`; candidate secondary table `0x03E0A1E0` is unresolved. Do not mistake the primary table for all effective runtime assets.
- 76 records at WM2000 RAM `0x800411B0`: 58 records with 200-byte moves and 30-byte abilities files (includes possible managers), 16 edit placeholders, 2 empty/dummy. Four readable looks per record. Main mapping RAM `0x80000400` -> ROM `0x1000`; extra bounded empirical window RAM `0x80400000` -> ROM `0x01EFE000` (0x8000 tested; actual DMA extent not established).
- Pilot Brian Pillman: slot 31, source ID 0x0503, moves 986, abilities 985. Source unpack routine 0x80004D0C executed by bounded developer interpreter. 292 slots/50 ability fields, 143 occupied: 106 unique exact-animation candidates, 23 name-only, 14 unresolved. 149 zero/sentinel. 184/186 referenced primary animation files same as retail WM2000; changed 0x2796 and 0x27C6. Names and animation matches are candidates, not validated target moves. Do not reuse retail Droz slot/captures; 21 of 36 bytes differ per costume. Need target legality, special slot remaps, flags and animation/move library packing; no target moveset generated.
- Rerun during handoff: probe output identical, source move IDs and instruction count matched. Archived three-ROM comparison not independently rerun during handoff. All graphics, ports, registration and Windows game tests remain open.

## Next gates
1. Confirm exact baseline build and protect saves. Implement version-specific adapter and resolve runtime asset overrides. Real model/face/4 attires and portrait through hack-specific capture or validated builder. Use existing rig architecture rather than requiring user tools.
2. Finish validated moveset/AI conversion; register one independent Pillman variant, never overwrite native or custom IDs. No false success from placeholder assets.
3. One consolidated Windows preview; test selection, match, Edit Mode/save reload and all applicable modes. Only after acceptance enable bulk import and `roms/` scanning. Ensure re-import idempotence and preservation of user edits.
4. Generalize per-source adapters; target all AKI families and known hacks incrementally. No promise of arbitrary ROM compatibility. Unsupported hashes fail safely; structural checks plus known version profiles. New profiles need tests.

## Earlier Freem research (historical; not production)
Legacy sources in `legacy-freem/` cover 98 VPW2 Freem records and four source look references per record, actual match capture of Misawa/Kawada, an experimental model conversion. The historical Alpha 04 model used one captured attire repeated, approximate layer composition, generated portrait and borrowed moveset. Subsequent user reported Misawa v2 appearance/moveset satisfactory, but it was not proven exact source moveset or generic auto-import. No older binary asset packs carried into this handoff. Keep separate from Saturday Night and do not reproduce the manual workflow as end-user requirement.

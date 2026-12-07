# WCW Saturday Night Remastered USA v1.0 — importer probe

Target: Ultimate No Mercy 0.87.0, independent from Ultimate VPW Deluxe.

## Verified on the supplied ROM
- Big-endian N64, 67,108,864 bytes, title `WCW Sat Night BAMP`.
- SHA-1 `da9f80bbc2179267538cc46fffc29fd3da2b2ec8`.
- SHA-256 `53e9f548a364da34c311a1e74b0ca775325d70ef76e23f22f6b1b161fe56063d`.
- Primary static table candidate at ROM `0x03E00000`, 10,360 boundaries (0x2878), 10,359 strictly positive file ranges, 3,215 compression flags. Data base `0x00144AA0`, end `0x01012112`. Standard WM2000 table offset `0x011778BE` does not work on this ROM.
- Original WM2000 roster pointer table at RAM `0x800411B0`, 76 records, same record layout as upstream `ri_wmroster.cpp`.
- Main mapping RAM `0x80000400` -> ROM `0x1000`; main segment ends at ROM `0x144AA0` (upstream WM2000 layout).
- Extended data window empirically matches RAM `0x80400000` -> ROM `0x01EFE000`. Brian Pillman name pointer `0x80402DC0` resolves to `0x01F00DC0`; edit names and extended looks also resolve. The probe bounds this mapping to 0x8000 bytes; actual runtime DMA extent is not established.
- All 76 records have distinct source IDs and readable names and four 36-byte look references. 58 records have nonzero moves/abilities references and their primary static file ranges have exactly 200/30 bytes, respectively, without compression. 16 original/edit placeholders and 2 empty/dummy records lack these files. 58 includes managers and other potentially non-playable records.
- Possible secondary table starts at `0x03E0A1E0`; values jump to ROM offsets near `0x039BB560`. Semantics and runtime override mechanism are NOT validated. Do not assume primary table covers all assets.

## Integration recommendation (not implemented)
1. Pin actual 0.87.0 source revision. Reference main-branch upstream `exe/WWFNoMercyRecomp/src/romimport/ri_roms.cpp`, `ri_wmroster.cpp`, `ri_wmimport.cpp`, and Badd Blood path. The release archive contains per-wrestler WM2000 JSON and frozen capture indexes; these are tied to the original game, not the hack.
2. Add a separate exact-fingerprint adapter, retain vanilla WM2000 detection. Use bounded ROM mappings and investigate runtime extended table/asset overrides before conversion.
3. Generate hack-specific roster records and unique IDs; skip placeholders, classify managers by actual role. Never reuse vanilla WM2000 per-character fixes or frozen captures blindly. Investigate remapped model IDs and rig capture data.
4. Pilot Brian Pillman (slot 31, source ID 0x0503, moves 986, abilities 985) because his name exercises the relocated data window. Use source assets, four costumes where valid, correct moves/finisher and portrait. Never use a substitute wrestler as a successful result.
5. Test in Windows game, including Edit Mode, saves, all match types, no native roster overwrite. Then extend to bulk import and automatic roms-directory scan with versioned manifest and idempotence.
6. Build only Windows x64 game packages. No proprietary ROM or extracted binary assets in source or distributed packages. Local extraction from lawful user ROM; upstream license obligations apply.

## Files
- `probe.py`: standalone read-only developer diagnostic, standard-library only; writes JSON metadata, not game assets. User does not need Python; this is intended for Codex or developer environment.
- `probe_result.json`: actual output produced on supplied ROM. No model/texture/animation/moveset bytes included.

## Test status
Actual test: PASS, 76 records, 58 named records with expected file sizes. No game executable built or changed, no model or moveset conversion or in-game verification. The probe is not an installable mod. The source inspected was upstream main; exact release source equivalence is not established. No GitHub repository changed.

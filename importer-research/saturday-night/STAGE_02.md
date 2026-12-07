# Saturday Night Remastered v1.0 → Ultimate No Mercy 0.87.0: Brian Pillman pilot, stage 2

Developer diagnostic; not an installable mod. No ROM, texture, model, animation, or packed moveset bytes included. Do not copy to game folder. No user-side Python or development tools needed.

## Actual tests
- Source hash checked against prior probe. Destination ROM is No Mercy USA Rev 1 (SHA-1 91cee3d096f4a76644d8b35b9aead6448909abd1), comparison retail WM2000 USA (442d417a52ed672ca1a47e7261a5414debb1e27a). Both were read from the user's 0.87.0 archive, normalized to big-endian.
- Brian Pillman: source slot 31, source ID 0x0503, moves file 986, abilities 985. Run source routine at 0x80004D0C in a bounded integer MIPS interpreter. 84,362 instructions, 292 slots and 50 ability fields read; no native game build performed.
- Compare complete 10-entry animation groups using SHA-256 of decompressed animation files, following the general upstream WM move matching method. Of 143 occupied slots: 106 unique exact-animation candidates, 23 name-only candidates, 14 unresolved; 149 zero/sentinel fields excluded. Candidate != validated target move: legality, slot remapping (e.g. WM slots 86/90/94/98), flags, move properties, abilities, and library/packing still need validation. No fallback selected.
- 184/186 referenced primary animation files are identical to original WM2000; changed IDs 10134 (0x2796) and 10182 (0x27C6). Primary table only; possible runtime overrides still unverified.
- Vanilla WM2000 source slot 31 is Droz. Each of the four Pillman appearance records differs in 21 of 36 bytes from the respective retail Droz record. Never reuse vanilla rig captures by slot alone. This does not establish the visual appearance of any costume.

## Files and reproduction (developer environment only)
`probe.py` validates the exact Saturday Night ROM and primary table. `pillman_decode.py` is a bounded source unpack diagnostic; not intended as a general MIPS emulator. `map_pillman.py` produces candidate metadata, and `pillman_mapping.json` is the observed report. No proprietary binary assets emitted.

`python map_pillman.py <SaturdayNight.z64> <NoMercyRev1> <WM2000.z64> --out report.json`

Source reference: https://github.com/shadynightinteractive/ultimate-no-mercy (main, exact 0.87.0 source correspondence not established), `exe/WWFNoMercyRecomp/src/romimport/ri_wmmoves.cpp`, `ri_wmroster.cpp`, `ri_roms.cpp`, `ri_wmimport.cpp`. Implementation here is a diagnostic, not a patch to upstream.

## Next integration gate
Use a hack-specific model capture or validated static model builder and resolve extended file mappings; do not substitute the vanilla Droz rig. Preserve source face and all four attires, generate No Mercy model descriptors/pool and portrait, finish moveset mapping (including actual target slot constraints and library), then verify in an isolated Windows 0.87.0 test copy. No wrestler.json or moves.json, model, game registration, or EXE provided yet. No repo or save modified. No claim of playable wrestler or auto-import.

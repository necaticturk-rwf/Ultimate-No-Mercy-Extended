# NMU Backstage Asset Extraction Toolkit (M5.2.0)

Reads the player's **own** WWF No Mercy (USA) Rev 1 ROM and writes reference assets of the backstage sets (Locker Room,
Bar / Pool Hall, Hallway) as per-piece OBJ / MTL / PNG, the original binaries, previews and manifests. Pure Python 3.8+
(standard library only), Windows `.bat` launchers. **No game data is in this repository**, and the output folder
(`NMU_Backstage_Reference_Assets/`) is git-ignored.

**Status: M5.2.0 REAL-ROM VERIFIED / APPROVED (2026-12-21)** for Locker Room, Pool Hall and Hallway (249 meshes, 0 warnings; see [`documentation/EXTRACTION_REPORT.md`](documentation/EXTRACTION_REPORT.md) section 0). Release: `nmu-backstage-extraction-v0.1.1`.

User instructions: [`START HERE.txt`](START%20HERE.txt). Technical documents: [`documentation/`](documentation/).
Self-test (synthetic ROM, no game data): `python -I tests/test_synthetic.py`.

| File | Purpose |
|---|---|
| `1 - Extract Locker Room.bat` | step 1: stage 24 only |
| `2 - Extract Pool Hall and Hallway.bat` | step 2 (refuses to run before step 1 produced a result): stages 21, 20 |
| `tools/nmu_bse/romfs.py` | ROM byte order, SHA-1, AKI file table, AKI LZSS (port of `ri_roms.cpp`) |
| `tools/nmu_bse/scene_tables.py` | close-scene tables at RAM `0x80050000 + offset`, from the ROM's main segment or a RAM snapshot |
| `tools/nmu_bse/aki.py` | AKI mesh and texture decoding (the game's reader: `rr_model.py mesh()`, `ri_wmmesh.cpp`) |
| `tools/nmu_bse/objout.py`, `pngio.py`, `render.py` | OBJ / MTL, PNG, software preview renderer |
| `tools/nmu_bse/extract.py` | the driver |

# NMU_Backstage_Reference_Assets

Reference extraction of No Mercy's backstage sets, made on this computer from the player's own ROM by the
NMU Backstage Asset Extraction Toolkit (see `documentation/`). **Private reference material: it holds the original game's
data. Do not commit or publish it.**

* `<Room>/original_meshes/` original mesh binaries (`mesh_0xNNNN.bin`, the game's file numbers)
* `<Room>/models/` one OBJ + MTL per original piece, `<group>_<order>_mesh_<id>.obj` (names are original IDs; no invented semantics); `models/semantic/` only after you name pieces
* `<Room>/textures/` PNG (RGBA), `textures/indexed/` PNG with the original palette indices, `textures/raw/` original texture binaries
* `<Room>/palettes/` original palette binaries and JSON (RGBA5551 values)
* `<Room>/vertex_colors/` raw vertex colour bytes per piece (CSV)
* `<Room>/assembled/` all pieces in one OBJ, in the game's draw order
* `<Room>/previews/` perspective, top, front, wireframe, asset sheet, texture sheet (made from the extracted data)
* `<Room>/asset_manifest.json`, `scene_layout.json` ids, sizes, counts, materials, conversion status, scene tables
* `documentation/` the technical reference, the mesh format findings, the extraction report and `MEASURED_SUMMARY.md` (numbers measured in this run)
* `tools/` the extraction code (re-run: `python -I tools/run_extract.py --help`)

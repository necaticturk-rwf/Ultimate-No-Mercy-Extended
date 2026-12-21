# M5.2.0 extraction report: Native Backstage Asset Extraction

Status (v0.1.1): **Locker Room extraction verified on a real WWF No Mercy (USA) Rev 1 ROM (PASS, section 0).** Pool Hall and Hallway use the same code
and are not yet verified on the real ROM; Parking Lot and Boiler Room are out of scope. Sections 1-8 below describe the method and the pre-run risk list as written
before the first real run; section 0 says what the real run settled.

## 0. Real-ROM verification: Locker Room (PASS)

Run by the player with toolkit v0.1 on their own Rev 1 ROM (results as reported by the player; the files themselves are private and are not in the repository):

| Item | Result |
|---|---|
| Unique mesh files | 92 |
| Vertices | 1,122 |
| Triangles | 1,079 |
| Unique texture/palette pairs | 30 |
| Extraction warnings | 0 |
| Independent check | ChatGPT inspected the OBJ, MTL, PNG, manifest and geometry data separately and found them consistent |

What this settles from the risk table (section 5): R2 (the Rev 1 file table and the file reading) and R3/R7 for the Locker Room (the piece lists and textures decode without
warnings). Not recorded in the report given to this study, so **not claimed**: which table source was used (ROM or snapshot, R1), what the single / break / animated groups
contained and which reading fitted (R4), and the observed values of the unknown flags (R6). They are in the player's `run_log.txt`, `scene_layout.json` and `MEASURED_SUMMARY.md`.
Still unverified: the in-game look of the pieces, the meaning of vertex bytes 5-7 (R5), and Pool Hall / Hallway on the real ROM.

## 0.1 v0.1.1: the Pool Hall + Hallway launcher fix

* **Bug:** `2 - Extract Pool Hall and Hallway.bat` called `bse.cmd Pool_Hall,Hallway "%~1"`. cmd.exe treats an unquoted comma as an argument separator, so `%~1` was
  `Pool_Hall` and `%~2` (the "dropped file") was `Hallway`, which became `--rom Hallway` (`FileNotFoundError: 'Hallway'`, banner `rooms: Pool_Hall`).
* **Fix:** the room list is quoted in the launcher and passed quoted to the extractor (`--rooms "%ROOMS%"`).
* **Second defect found while checking this:** the second run overwrote `run_log.txt` and `documentation/MEASURED_SUMMARY.md` with only its own rooms, which would have
  dropped the Locker Room record. The log is now appended and the summary is rebuilt from every room folder's manifest. Room folders, manifests and model files were never touched by the second run.
* **Regression tests:** `tests/test_synthetic.py` (two runs keep Locker_Room; the comma list is two rooms) and the Windows CI step "Regression - both rooms through the .bat files":
  step 2 must refuse before step 1, then step 1 and step 2 run from a stand-in game folder on a synthetic ROM, the banner must name both rooms, Locker_Room's manifest must be byte-identical,
  and the summary and log must keep all three rooms. (`NMU_BSE_EXTRA` is a test hook that appends extractor options; unset in normal use.)

## 1. Existing material used (not repeated)

CUSTOM_ENVIRONMENTS_FEASIBILITY.md (tables, Option A, asset requirements), LOCATION_REFERENCE.md (stages 20-24, mark space),
SNAPSHOT_1_FINDINGS.md (units, facing, snapshot facility), NMU_BACKSTAGE_LOCATION_LIBRARY.md and `backstage_geometry.json` (mark and
camera coordinates), `mod/src/arena.c` + `arena_entrance.c` (table offsets), the mod's copy of the scene builder
(`lifted_changed.inc build_closeup_scene_mod_copy`), `tools/romrender/rr_model.py mesh()` and `ri_wmmesh.cpp` (mesh reader/writer),
`ri_roms.cpp` / `roms.py` (ROM files, LZSS), `arena_folder.py` (palette/texture layout), `arenas_entrance.py` (units, draw order, colours).

## 2. Reuse of the existing arena tools

| Tool | Reusable? | How |
|---|---|---|
| `ri_roms.cpp` / `roms.py` (file table, LZSS, fingerprint) | **Yes, ported** | `romfs.py`: same table (Rev 1: `0x16C31D8`, 19,459 entries, base `0x1BD150`), same rules |
| `ri_wmmesh.cpp`, `rr_model.py mesh()` (mesh reader) | **Yes, ported** | `aki.py`; the full reader (alt meshes, page nibbles, index mask) |
| `arena_folder.py` (palette 32 bytes, 64×64 CI4) | Yes, format only | its tool reads the **mod's** pack (`build/wmport.bin`), not the ROM: cannot be used as is |
| `arenas_entrance.py`, `arenas*.py` | Format/convention source only | they **import** arena data from other games (Revenge, WM2000) into No Mercy; they read `/tmp/...` extractions that do not exist here. Nothing exports No Mercy's own backstage sets |
| `nmu_extract.c` (RAM snapshot reader) | Reused as the **optional fallback**: same `.rdram.bin` layout | `scene_tables.SnapshotImage` |
| `romrender/rr.py` | Format source (texture header, wrap) | `render.py` is a new stdlib-only renderer so the BAT needs no Pillow |

Conclusion: no existing tool **exports** No Mercy's own scene pieces to OBJ/PNG; the new part is small (table reader, OBJ/MTL/PNG writers,
previews) on top of ported, already-proven decoders. This is **not** a large reverse-engineering job, so no scope extension was needed.

## 3. Method

1. Find the ROM by SHA-1 (`91cee3d0…`, WWF No Mercy (USA) Rev 1) in the game's `roms` folder (or a dropped file); refuse any other unless `--force`.
2. Read the close-scene tables (RAM `0x80050000 + offset`, index = stage − 10: locker room 14, bar 11, hallway 10) from the ROM's main
   segment (RAM `0x80000400` = ROM `0x1000`); if that does not look valid, from a RAM snapshot. Sanity lines say which source was used.
3. For every listed piece: mesh file, palette file *P*, texture file *P + 1* from the ROM file table; save the **original binaries**; decode; write per-piece
   OBJ + MTL + PNG, vertex-colour CSV, indexed PNG, palette JSON; one assembled OBJ; scene layout; manifest; previews.
4. No semantic splitting or renaming: files are named `<group>_<order>_mesh_<id>`; names such as `locker`/`door` are applied only from a
   `semantic_names.json` the player fills in after looking at the previews.

## 4. What was verified here (synthetic only)

`python -I tests/test_synthetic.py`: 65 checks pass — LZSS (literals + back-references) and file-table round trip; mesh header/position/UV/page/alt decoding;
CI4 and CI8 textures with wrap flags; table reading from a ROM image **and** from a snapshot image (including the byte-swapped RAM layout); OBJ values;
raw mesh binary identity; PNG/preview output; groups and order; three rooms. This shows the code does what the documents say. It does not show that the
documents' assumptions hold on the real ROM.

## 5. Not verified: the risks of the first real run

| # | Assumption | If wrong | What the run tells you |
|---|---|---|---|
| R1 | The tables sit in the ROM's main segment with RAM = ROM − `0x1000` + `0x80000400` (from `dump.toml`: `main_1050` at ROM `0x1050`) | tables unreadable | the line `tables from rom: …` says valid or not; then the snapshot fallback is used |
| R2 | Rev 1 file table `0x16C31D8` / 19,459 / `0x1BD150` | wrong files | the fingerprint check and the mesh plausibility check (`bad_triangles`, `short mesh file` warnings) |
| R3 | Main and extra groups: mesh/palette `u16` lists | fewer pieces than the game draws | compare piece counts with the previews |
| R4 | **single / break / animated** groups: the builder's decompiled code shows the table offsets and counts but not fully the inner layout of the animated lists | those groups empty or wrong | `scene_layout.json` `groups[].reading` (which of two readings fitted) and `notes`; the tool exports **nothing** it cannot validate as a mesh |
| R5 | Vertex bytes 5-7 are colours (vs normals) | colours in OBJ are really normals | raw bytes are kept; the previews do not use them |
| R6 | Meaning of flags (`d1` bit 7, `d3`, triangle bit 7, texture bytes 3/6/7) | none for the export | values are tabulated in `MEASURED_SUMMARY.md` |
| R7 | Textures are CI4/CI8 | a texture of another kind is left raw | manifest `conversion.texture` |

Not exported at all (explicitly): per-frame motion of animated/break pieces (code, not data), how the scene place's turn is applied,
lighting, the camera paths (already in `backstage_geometry.json`), character height (not in any file this study can read).

## 6. What the player must provide

* **The ROM, nothing else**: *WWF No Mercy (USA) (Rev 1)* — the same ROM the game already uses, in the game's `roms` folder
  (`.z64`, `.n64`, `.v64` or a `.zip` with it; SHA-1 of the big-endian image `91cee3d096f4a76644d8b35b9aead6448909abd1`). If
  the game runs, it is already there. Unzip the toolkit into the game folder, or drag the ROM onto the `.bat`.
* **A RAM snapshot only as a fallback** (R1): run the NMU Cutscene Lab's `1 - Take a snapshot.bat` (any story scene; the tables are static data, so the
  lab's own scene is enough), then drag the `*.rdram.bin` onto `1 - Extract Locker Room.bat`.
* To report back: `run_log.txt`, `asset_manifest.json`, `scene_layout.json`, and a description or screenshots of `previews/asset_sheet.png` and `perspective.png`. Not the
  OBJ/PNG/BIN files in a public place.

## 7. Output delivered by this stage

Toolkit (in the repository, no game data): `nmu-lab/backstage-extraction/NMU_Backstage_Asset_Extraction_Toolkit/`. Locally generated on the player's computer (git-ignored):
`NMU_Backstage_Reference_Assets/` in the layout requested (room folders with `original_meshes/ models/ textures/ palettes/ vertex_colors/ assembled/ previews/`,
`asset_manifest.json`, `scene_layout.json`; `documentation/`; `tools/`; `README.md`). Pool Hall and Hallway use the same code; their `.bat` refuses to run before Locker Room has a result.

## 8. Scope check

No loader work, no new venue, no change to the game's models, the 0.7.0 add-on, the approved story JSONs, saves, SOUND, or the manager entrance work; the 93 original stories are untouched
(only new files under `nmu-lab/backstage-extraction/`). Parking Lot and Boiler Room are out of scope (the tables are readable by the code, but the `.bat` files do not run them).
**Waiting for approval after the Locker Room run; the Custom Environment Loader (M5.2) has not been started.**

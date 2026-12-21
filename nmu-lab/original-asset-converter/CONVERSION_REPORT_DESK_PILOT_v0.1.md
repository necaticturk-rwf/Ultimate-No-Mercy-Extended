# M5.2.2 conversion report: Executive Desk Pilot v0.1

**Status: STATIC CONVERSION + DECODE ROUND TRIP PASS. NOT VERIFIED IN THE GAME.** Nothing below is a game result.
Input: the package ChatGPT produced (7 OBJ/MTL parts, 168 vertices, 84 triangles, four 64x64 4-bit textures). Converter `nmu_oac 0.1.0`, branch
`claude/quirky-bohr-9nsxch`. The package and the converted binaries are not in the repo (the binaries land in the git-ignored `out/`).

## Result (default: scale 6, offset 0, page 0, WM_LOOK set, vertex bytes 255,255,255)
| Part (draw order of `scene_layout.json`) | Texture | Mesh file | Header | v / t | Round trip |
|---|---|---|---|---|---|
| desk_desktop | desk_top | 236 B | `05980c0000000000` | 24 / 12 | pass |
| desk_apron | desk_trim | 236 B | same | 24 / 12 | pass |
| desk_left_pedestal (converted first, alone) | desk_pedestal | 236 B | same | 24 / 12 | pass |
| desk_right_pedestal | desk_pedestal | 236 B | same | 24 / 12 | pass |
| desk_modesty_panel | desk_panel | 236 B | same | 24 / 12 | pass |
| desk_left_plinth | desk_trim | 236 B | same | 24 / 12 | pass |
| desk_right_plinth | desk_trim | 236 B | same | 24 / 12 | pass |

Textures: `desk_top` (9 colours used), `desk_trim` (8), `desk_pedestal` (11), `desk_panel` (10): each 2056 B texture (`3f3f001002020606` + 2048 B) and
32 B palette (16 entries, opaque, identical in all four). All seven parts equal the manifest's `encoding_candidate` (scale 6, offsets 0, page 0).
The mesh header decodes to scale 6 (byte 0 = 5), 24 points (0x98 = 0x80 | 24), 12 triangles, byte 3 = 0, offsets 0, page 0.

## What the round trip checked (each part: 15 checks; each texture: 9)
Decoded by the toolkit's `nmu_bse.aki` **and** by a transcription of the game's `convert_mesh_points` (`encode.game_points`):
vertex and triangle counts; **positions exactly equal** to the OBJ integers (error 0) in both readers; triangle index order and winding unchanged, no high
index bits, none out of range; texels exactly `(u*64, (1-v)*64)` (deviation 0); the game's stored texture coordinate = `texel*32 + 8` (the engine's quarter-texel bias is applied by the game, not baked in); vertex bytes;
flags; even length; bounding box = manifest; s8 range. Textures: size, **pixel indices identical to the indexed PNG**, palette entries identical to the manifest hex,
opaque, clamp/clamp, no index outside the palette, decoded RGB = palette entry for every pixel.
Also: re-runs are byte-identical; `--scale auto --offset auto` (the repo writer's rule) round-trips too and is byte-identical to `mod/gen/arenas_ring.py Mesh.file()`;
a doctored off-grid vertex, a missing texture, a quad, a 168-vertex mesh, 17 colours and similar inputs are refused. Tests: `python -I tests/test_converter.py <package>`:
67 checks, 0 failed (37 without the package).

## Decisions and limitations (UNVERIFIED unless the game code says so)
1. **Quantization:** none for positions (the coordinates sit on the 6-unit grid; anything off-grid is an error, not rounded). UVs: the converter accepts up to 0.01 texel of distance
   from an integer texel and rounds; the pilot's UVs were exact (maximum deviation 0.0 in all seven parts), so nothing was rounded.
2. **Offsets:** the package's candidate (all zero) is used. The repo writer would centre each part (e.g. offset -1 for the left pedestal); both decode to identical points.
3. **Vertex bytes 5-7 (255,255,255) and mesh byte 1 bit 7 (WM_LOOK):** this was the package's `UNRESOLVED_ENGINE_MODE`. `convert_mesh_points` copies the bytes as three colour
   bytes plus alpha 255; the repo's WM2000 import uses WM_LOOK plus 255 for "the picture as it is". Whether this renders the desk textures unmodified on a real
   close-scene mesh is **not tested**. Fallbacks by option: `--plain`, `--vertex-rgb 200,200,200` (the `lit()` precedent).
4. Mesh byte 3 = 0 and texture header bytes 2-3 / 6-7 follow the repo's own generated files; their meaning was not tested with this asset.
5. The desk is converted as 7 parts of 24 vertices; the 168-vertex combined mesh cannot be a native part. Triangles are limited to 127 per file here (repo writer's rule).
6. Not examined: how the scene builder orders/clips these pieces, collision, lighting on stage 24, the desk's size against a wrestler (character scale unknown).

## Proposed next stage (not started): M5.2.3 temporary loader smoke test
Small and reversible, **not** a room replacement and **not** the Custom Environment Loader:
1. Carrier: Locker Room (stage 24) only if the existing `arena_close` redirection (`mod/src/arena.c`, `arena_entrance.c`) can add pieces without replacing the stock ones; otherwise a
   close scene that is already custom. Inject in memory at scene build; no ROM or save change; one switch (file/env) to turn it off.
2. Step 1: only `desk_left_pedestal` with its texture and palette, placed once at a known spot; the mod logs the injected counts and addresses actually used.
3. Step 2: all seven parts in `scene_layout.json` order with one shared placement.
4. Stop at the first crash, black or garbled piece; the log, a screenshot and the choice among {WM_LOOK on/off, vertex bytes 255/200} decide the result.
5. Only after you see it in the game would anything in this report be marked VERIFIED.

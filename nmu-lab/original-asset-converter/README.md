# NMU Original Asset Converter (M5.2.2)

Converts an **original** NMU asset package (OBJ/MTL parts + indexed 64x64 PNG textures, as made for the Executive Desk Pilot v0.1) into
No Mercy's native files: one **mesh file** per part, one **texture file + palette file** per texture. Python standard library only
(the decode round trip reuses the extraction toolkit's reader, `../backstage-extraction/.../tools/nmu_bse/aki.py`).

**Status: STATIC CONVERSION AND DECODE ROUND TRIP ONLY. NOTHING HERE IS VERIFIED IN THE GAME.** No loader exists yet (M5.2.3 is a proposal,
see `CONVERSION_REPORT_DESK_PILOT_v0.1.md`).

```
python -I convert.py <package_dir> <out_dir>                       all parts
python -I convert.py <package_dir> <out_dir> --part desk_left_pedestal    one part
        [--scale 6|auto] [--offset zero|auto] [--plain] [--vertex-rgb 255,255,255]
python -I tests/test_converter.py [<package_dir>]                  37 synthetic checks (+30 on the supplied package)
```
Windows: drag the unpacked package folder onto `Convert Original Asset.bat` (uses `runtime\python.exe` of the toolkit ZIP when it sits next to it,
else the Python on PATH). Output (`out\`, git-ignored): `meshes\*.mesh.bin`, `textures\*.tex.bin`, `palettes\*.pal.bin`, `conversion_report.json`.

## What is written (every rule traced to existing repo code)
| File | Layout | Source of the rule |
|---|---|---|
| mesh | `[scale-1, flags\|nv, nt, b3, off x, off y, off z, page]`, 8-byte points `x y z (s8) u v (u8) r g b`, 3-byte triangles, padded even | `ri_wmmesh.cpp Mesh::file_opt`, `mod/gen/arenas_ring.py Mesh.file`; reader `convert_mesh_points` (`lifted.cpp:27396`) |
| position | exact `(s8 + offset*16) * scale`; no rounding: a coordinate that does not fit is an error | same |
| UV | OBJ `(u, v)` -> texel `(u*w, (1-v)*h)`, integers (|error| <= 0.01 texel, else error), stored without the engine's `+8` quarter-texel bias (the game adds `(texel<<5)+8`) | `aki.py`, `convert_mesh_points` |
| texture | `[w-1, h-1, 0, 16, wrapS, wrapT, log2 w, log2 h]` + 4-bit pixels, high nibble first; clamp = 2 | `mod/gen/arenas_stages.py`, `wmport.py tex_size` |
| palette | 16 x u16 big-endian RGBA5551, alpha bit 1 = opaque; PNG PLTE r8 >> 3 | `aki.decode_palette` |

Defaults follow the pilot's `encoding_candidate`: scale 6, offset bytes 0, page 0 (all seven parts match it). `--scale auto --offset auto` reproduces
`file_opt` and is byte-identical with `arenas_ring.Mesh.file()` (tested). Both decode to the same positions.

Fail-fast: more than 127 vertices or 127 triangles (the repo writer's limit; the header byte could hold 255 triangles, unproven), a coordinate that is
not an integer or does not fit s8 at the scale, a bad or relative index, a quad, several objects/materials, a missing or non-indexed texture,
more than 16 colours, index past the palette, a non power-of-two size, tRNS transparency, a manifest mismatch (counts, bbox, material, palette hex).
The 168-vertex `assembled` OBJ is refused (several objects) and is not a native part.

## UNVERIFIED (not proven by game code or by the game) -- recorded per part in `conversion_report.json`
1. **Mesh byte 1 bit 7 (`WM_LOOK`, set by default).** The repo's WM2000 import sets it for "the picture as it is" (combiner `FC15FE2B`);
   `convert_mesh_points` does not read it. Not tested with this asset. `--plain` clears it.
2. **Vertex bytes 5-7 = 255,255,255.** `convert_mesh_points` copies them into the point's 3 colour bytes (alpha 255); whether the combiner uses them as
   colours or normals for this mesh is not proven. 255 follows the WM_LOOK imports; `lit()` close-scene pieces use 200 grey (`--vertex-rgb 200,200,200`).
3. **Mesh byte 3 = 0** (the repo's generated meshes use 0; meaning unknown).
4. **Texture header bytes 2-3, 6-7** follow the repo's generated textures; not tested with this asset.
5. Texture/mesh **draw order, depth sorting, the 392-part scene capacity, one-picture-per-piece** are scene-builder facts, untested for the desk.
6. Character scale and the desk's size relative to wrestlers are unknown (package says so too).

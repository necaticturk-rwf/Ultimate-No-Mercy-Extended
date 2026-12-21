# AKI mesh and texture format: findings (M5.2.0)

Scope: the mesh / texture / palette files No Mercy's scene code reads (the "AKI" format shared by AKI's N64 games). Everything
here is from the project's source, not from guessing. Tags: **[SOURCE]** read from the game's reader or the project's
generators; **[DOC]** stated in a project document; **[UNVERIFIED]** not established; **[SYNTHETIC]** exercised only by the
self-test's made-up files.

## 1. Where the files are

* The ROM keeps its files in a table of u32 offsets (Rev 1: table at ROM `0x16C31D8`, 19,459 entries, data base `0x1BD150`;
  files are numbered from 1). Bit 0 of an entry = packed with AKI's LZSS (4 KB ring from `0xFEE`, flag byte per 8 items,
  low bit first: 1 = literal, 0 = 12-bit ring place + 4-bit length + 3; a big-endian u32 unpacked size comes first). **[SOURCE]**
  `romimport/ri_roms.cpp`, `tools/romimport/roms.py`. The toolkit's `romfs.py` is a port. **[SYNTHETIC]** for the packer round trip.
* A picture is two files: palette file *P* and texture file *P + 1*. **[SOURCE]** (`arenas_entrance.py`, `arena_folder.py`, scene
  builder `set_part_picture(tex = pal + 1, pal)`).

## 2. Mesh file (big-endian bytes)

| Bytes | Meaning | Tag |
|---|---|---|
| `d[0]` bit 7 | "alt": two 16-bit texture coordinates per vertex, no colour bytes (the game then uses colour `0xC8` grey) | SOURCE (`rr_model.py mesh()`) |
| `d[0]` bits 0-6 | scale − 1 (scale 1..128) | SOURCE |
| `d[1]` bit 7 | flag; kept, meaning unknown (`ri_wmmesh.cpp`: `b1`; pieces are joined only when equal) | SOURCE for the field, UNVERIFIED meaning |
| `d[1]` bits 0-6 | vertex count nv (≤ 127) | SOURCE |
| `d[2]` | triangle count nt (≤ 255) | SOURCE |
| `d[3]` | flag byte; kept, meaning unknown (`b3`) | SOURCE field, UNVERIFIED meaning |
| `d[4..6]` | offset x, y, z: s8, in units of 16 | SOURCE |
| `d[7]` | texture page: high nibble = u base × 16 texels, low nibble = v base × 16 texels | SOURCE |
| vertex i (8 bytes at `8 + 8i`) | x y z (s8); u v (u8 texels); r g b (bytes). Alt: x y z, u16 u, u16 v, 1 extra byte | SOURCE |
| triangle j (3 bytes at `8 + 8 nv + 3j`) | vertex indices; the game masks them with `0x7F` | SOURCE |

* **Position** = (s8 + offset × 16) × scale, in game units. Reach per mesh: |coordinate| ≤ (127 + 127 × 16) × 128 in theory;
  every coordinate is an integer multiple of the scale. **[SOURCE]**
* **Texture coordinate** (game, 10.5 fixed point) = `((byte + page × 16) << 5) + 8`: the byte is in **texels**; the game adds a
  quarter-texel bias. The toolkit's OBJ `vt` = texel / texture size with v flipped, **without** the bias. Coordinates past
  the texture size are kept (the picture repeats, mirrors or clamps by its header). **[SOURCE]**
* **Bytes 5-7 of a non-alt vertex**: the project's generators treat them as vertex colours (`arenas_entrance.py lit()`; stage pieces
  of the arenas are grey 73, No Mercy's close scenes' own pieces run 42..223 and "the entrance light multiplies them"). The
  character meshes' reader (`rr_model.mesh`) reads the same bytes as signed normals. Which one a given piece's bytes are is
  decided by the display list mode, which this study did not decode. The toolkit therefore keeps the three raw bytes and writes
  them as colours in the OBJ (`v x y z r g b`) and unchanged (unsigned and signed) in `vertex_colors/*.csv`. **[UNVERIFIED]**

## 3. Texture and palette files

| Item | Detail | Tag |
|---|---|---|
| Texture header | `w − 1`, `h − 1`, kind (1 = 8 bits a pixel, otherwise 4 bits), byte 3 (unknown), wrap s (+4), wrap t (+5): bit 1 clamp, bit 0 mirror, else repeat; bytes 6-7 unknown; pixels from +8 (4-bit: high nibble first) | SOURCE (`rr.py texture_from_tex`) |
| Palette | RGBA5551, big-endian u16 each: 16 colours = 32 bytes for 4-bit pictures; 8-bit pictures use up to 256 | SOURCE / DOC (`arena_folder.py`) |
| Typical size | 64 × 64 at 4 bits (8 + 2,048 bytes); the arena aprons are 128 × 32 CI4; Revenge arena photos use CI8 64 × 32 tiles | DOC |
| Transparency | alpha = RGBA5551 bit 0. Colour index 0 is clear in the character photos; whether the scene pieces test the bit is not established | SOURCE for the bit, UNVERIFIED for scene use |
| PNG expansion | 5 → 8 bits by bit replication (`c << 3 | c >> 2`). The 5-bit values are in `palettes/*.json`, the indices in `textures/indexed/*.png` and the binaries in `textures/raw/` | toolkit |

## 4. What the toolkit converts and what it keeps raw

| Data | Converted | Kept raw |
|---|---|---|
| Geometry | positions (game units), triangles | original mesh binary |
| UV | texel → OBJ `vt` | `uv_texels` in the manifest source (the binary) |
| Colours | OBJ `v` extension | CSV (unsigned and signed bytes) |
| Texture | RGBA PNG + indexed PNG | texture binary, palette binary, palette JSON |
| Unknown flags (`d1` bit 7, `d3`, triangle bit 7, texture bytes 3, 6, 7) | not interpreted | copied into the manifest (`mesh_flags`, `triangle_index_high_bits_seen`, `texture.header_hex`) so the values seen on the real files can be tabulated |

Nothing is guessed: a file the reader cannot decode (short, bad kind) is left as "raw only" with the reason in the manifest.

## 5. Converting an OBJ back (requirements, for the later loader; nothing is built here)

Reference code: `ri_wmmesh.cpp Mesh::file_opt` and `mod/gen/arenas.py merge()` (both write this format). A new piece must:

1. have ≤ 127 vertices and ≤ 255 triangles per file (split larger objects; each piece is a separate mesh with its own picture);
2. have integer coordinates after dividing by a scale in 1..128 and subtracting `offset × 16` with offset in −128..127 (the writer searches the smallest scale that fits);
3. have texture coordinates in texels that fit one 256-texel window starting at a multiple of 16 (the page nibbles) — larger tiling needs the picture's wrap mode, not big coordinates;
4. use one picture per piece: 16 colours (RGBA5551) at 4 bits, or ≤ 256 at 8 bits (size up to 256 × 256 by the header; the hardware texture memory limit for the engine's display list is **not** established, so stay at the original sizes: 64 × 64 CI4 typical);
5. carry vertex bytes 5-7 as the originals do (colour/normal question above: copy from a comparable original piece until it is resolved);
6. be listed in a piece table (mesh file, palette file; texture = palette + 1) — the loader work (M5.2), not part of this stage.

Round-trip proof on real files is **not done** (needs the player's ROM): see EXTRACTION_REPORT.md §5.

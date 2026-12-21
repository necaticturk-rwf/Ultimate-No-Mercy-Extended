# NMU — Executive Desk Pilot v0.1
**Milestone:** M5.2.1 — Original Asset Production  
**Date:** 21 Dec 2026  
**Status:** source asset validated; AKI conversion, temporary loader and in-game testing are pending.

This is an independently designed, low-poly walnut executive desk with drawer units, brass pulls (painted into the texture), inset front detailing, and stepped trim. Intended for an original late-1990s/early-2000s wrestling promoter office. No extracted game asset, ROM, game texture, branded artwork, or original mesh is included.

## Dosya yapısı / Package structure
- models/ — 7 separate OBJ + MTL pairs, each one material, triangulated, asset-local coordinates already assembled around the same origin.
- textures/ — 4 original 64×64 RGB PNG atlases; textures/indexed/ contains exact matching 4-bit indexed PNGs, each with 16 opaque RGB555-compatible palette entries.
- assembled/ — combined OBJ + MTL for editing and visual inspection. **Do not encode the combined OBJ as one native mesh** (168 vertices exceeds the documented 127-vertex part limit).
- asset_manifest.json — geometry, paths, dimensions, palette RGB5 and RGBA5551 candidate values, scale/offset candidate, per-part texture tiles.
- scene_layout.json — common origin and part placements; all transforms are identity because geometry is already authored in assembled asset-local space.
- previews/ — actual textured model renders; lighting/background/exploded arrangement are preview-only, not actual game output.
- validate_source.py — local source validation (Python + Pillow); results in validation/source_validation.txt.
- CLAUDE_IMPLEMENTATION_BRIEF.md — instructions for M5.2.2 converter and a separately gated temporary loading test.

## Model
| Property | Value |
|---|---:|
| Width X | 264 game units |
| Height Y | 96 game units |
| Depth Z | 144 game units |
| Parts | 7 |
| Positions (including UV seam splits) | 168 |
| Triangles | 84 |
| Per-part positions / triangles | 24 / 12 |
| Textures / palettes | 4 |
| Texture sizes | 64×64 |
| Palettes | 16 entries, 8–11 entries used per texture |
| Ground / up | Y=0 / +Y |
| Visitor / owner side | +Z / −Z |
| Grid | 6 units |
| Native candidate scale | 6, zero offset; all positions fit signed 8-bit exactly before any scene transform |

These dimensions are a design choice, not a measured human height. Character proportion and collision must be checked in the game. All parts share the desk's center-floor origin: **apply a shared scene placement exactly once**. Any rotation or translated position baked into new meshes must pass a fresh native representability check. Independent mesh OBJ files have outward triangles and one matching VT per vertex. UVs are normalized OBJ bottom-up V; the integer native texel candidates are (u×64, (1−v)×64), currently in page 0, with clamp and opaque materials intended. The converter must confirm the game's quarter-texel bias and texture mode. Palette values are source candidates, not prebuilt game binary data. Vertex attribute bytes 5–7, draw-group/depth behavior, material setup, native texture header bytes and runtime injection must be researched by Claude; no values or hooks assumed here.

The first test should use desk_left_pedestal.obj as a single independent mesh (its authored base is at Y=6 with its separate plinth absent; it is not a bug if it appears six units above the floor). Then test the complete assembled placement of all seven parts. Make sure desk surfaces are not intersected by actors or camera. The meeting faces of assembled cuboids are internal; the game renderer's ordering may still need a fix, so inspect all sides. Drawers and pulls are static, not interactive. No character, sit animation, prop physics, wall collision, or native ID is provided.

## Turkish installation note
Bu ZIP **oyun klasörüne kurulan bir mod değildir**. Claude'a kaynak asset paketi olarak verin. Oyun, ROM, save, Directing 0.7.0 ve mevcut JSON dosyaları değişmez. Native dönüştürme ve geçici loader ayrı paket olarak geliştirilecek.

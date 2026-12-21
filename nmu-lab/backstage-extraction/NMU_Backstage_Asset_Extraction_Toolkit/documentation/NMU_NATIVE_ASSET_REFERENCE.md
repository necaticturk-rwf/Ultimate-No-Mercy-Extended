# NMU native asset reference: technical facts for making original backstage sets

For preparing **original** 3D sets (not copies) that match WWF No Mercy's modelling and graphics standard. All three extractions (Locker Room, Pool Hall, Hallway) have since passed on a real Rev 1 ROM and are approved
(EXTRACTION_REPORT.md section 0); the real numbers are in `MEASURED_SUMMARY.md` of the player's output. This text was written before the
first run on real files: it separates **engine facts** (from the project's source), **values observed in the game's memory**
(snapshot 1) and **numbers that only the real extraction can give** (these are filled in `MEASURED_SUMMARY.md`, which the
extraction writes next to this file). Tags: **[ENGINE]** read from the game's code/tables; **[SNAPSHOT 1]** read from the running
game's memory (2026-12-15); **[DOC]** in a project document; **[INFERRED]** computed from other values; **[MEASURED]** only in
`MEASURED_SUMMARY.md` after a run; **[UNVERIFIED]** not established. A gap is stated, not filled in.

## 1. Coordinate system and units

* Game units, **Y up**. The ring mat is ±280 at height 90 (No Mercy and Revenge share these units). [DOC: `arenas_entrance.py`]
* **Facing**: 4096 per full turn. Direction of a facing θ = `(x, z) = (sin θ, cos θ)`: facing 0 looks toward **+z**, 1024 toward +x,
  2048 toward −z, 3072 toward −x. All 99 stock marks are multiples of 512 (45°). [SNAPSHOT 1]
* The camera table keeps x mirrored relative to the marks (mark x = −camera x). [SNAPSHOT 1, `backstage_geometry.json`]
* The extraction's OBJ files are in these raw units and this axis order: no scaling, recentring or handedness change. Whether a
  right-handed viewer shows the set mirrored is a viewer matter; the previews are drawn from **+Z looking toward −Z with +X to the right**.
* A scene's own place `(x, y, z, turn)` is in `scene_layout.json` (`0x80050690 + 16 i`); how the engine applies the turn is [UNVERIFIED].

## 2. Scale references that exist in the data

| Reference | Value | Tag |
|---|---|---|
| Ring mat | ±280, y 90 | DOC |
| Face-off pair (spots 1 / 2) in the hall | z −60 and +60 (120 apart), facing each other | SNAPSHOT 1 |
| Closest face-off pair (marks 11 / 12) | 70 apart | SNAPSHOT 1 |
| Hall door starts → their ends | mark 55 (0, −600) → 56 (0, −50); mark 57 (−75, −650) → 58 (−75, −100): a 550-unit walk | SNAPSHOT 1 |
| Hall camera glide at a door | eye y 80 looking up 13° | SNAPSHOT 1 |
| Locker room camera two-shot | eye (339, 183, −379), looking down 6° | SNAPSHOT 1 |
| Pool hall close shot | eye y ≈ 250, looking down 24° | SNAPSHOT 1 |
| **Character height** | **not in this study's data** | [MEASURED] possible later from a wrestler's model files; until then UNVERIFIED |

Minimum space the original stories use (spots and doors; a **lower bound** of the walkable area, not wall positions) — mark space:

| Set | x | z | Spots |
|---|---|---|---|
| Hallway (stage 20) | −150 … 0 | −650 … 440 | 59, 60, 62, 64, 65, 63; doors 55, 57 |
| Locker Room (stage 24) | 0 … 350 | −180 … 225 | 38, 39, 40, 44, 45, 46, 47, 48 (+41, 42, 43) |
| Bar / Pool Hall (stage 21) | −125 … 300 | −40 … 200 | 51, 52, 49, 50, 53, 54 |

All marks are at y = 0 (floor). The room extents, wall and door sizes and furniture sizes come from the piece bounding boxes in
`MEASURED_SUMMARY.md` and each `asset_manifest.json` (`bbox_min`, `bbox_max`, `hints.extent`) — [MEASURED].

## 3. How a backstage set is built (engine facts)

* A set = the close-scene tables at RAM `0x80050000 + offset`, one entry per scene index; backstage stage = index − 10:
  hallway 20 → 10, bar 21 → 11, parking lot 22 → 12, boiler room 23 → 13, locker room 24 → 14. [ENGINE]
* Groups the builder loads (`build_closeup_scene`): **main** list (mesh ids, palette ids; texture = palette + 1; count; draw value 1000.0),
  **extra** list (own offset; draw value 500.0), **single** bone parts, **break** pieces (backstage breaks in areas 21 and 24:
  pieces dropping, swinging, flying), two **animated** lists stepped by frame tables at rate `0x2828`. [ENGINE for the groups; the layouts of
  the single / break / animated groups are partly verified: `scene_layout.json` says which reading fitted.]
* **No per-piece transform**: a mesh carries its own position in its vertices. Placing objects = baking them into the piece
  (scale + offset in the file header). [ENGINE]
* Draw order: the list order, flat floor pieces first; **no depth buffer between pieces** (a piece must be drawn behind the ones after it
  by order; overlapping coplanar geometry will fight). [DOC: `arenas_entrance.py`; `mod/README.txt`]
* Capacity: the scene's parts array holds **392** parts of 0x34 bytes. The game's own largest close scene is 73 pieces (RAW IS WAR). [DOC]

## 4. Engine limits versus observed values

| Item | Engine limit (hard) | Observed in the real files |
|---|---|---|
| Vertices per mesh file | 127 (7 bits) [ENGINE] | [MEASURED] per piece |
| Triangles per mesh file | 255 (u8) [ENGINE] | [MEASURED] |
| Vertex index | 7 bits (0x7F mask) [ENGINE] | [MEASURED] (`triangle_index_high_bits_seen`) |
| Coordinates | integer × scale (1..128) + offset × 16 (s8) [ENGINE] | scales seen: [MEASURED] |
| Texture coordinates | texel units in one 256-texel window from a multiple of 16; wrap per picture [ENGINE] | [MEASURED] |
| Texture size | header allows up to 256 × 256 [ENGINE]; the real texture memory limit of the engine's display list is [UNVERIFIED] | typical 64 × 64 CI4 [DOC]; per piece [MEASURED] |
| Palette | 16 colours RGBA5551 for 4-bit; 256 for 8-bit [ENGINE/DOC] | colours used per texture [MEASURED] |
| Pieces per scene | 392 parts [DOC] | counts per room [MEASURED] |
| Vertex colours | one byte triple per vertex; meaning raw/colour-or-normal [UNVERIFIED] | [MEASURED] CSVs |

## 5. UV mapping rules

* One UV per vertex (no split UVs): a vertex shared by two faces has the same UV on both. To get a hard texture seam, duplicate the vertex. [ENGINE]
* Texel units, origin top-left of the picture (the toolkit's OBJ flips v: `v_obj = 1 − v / height`). [ENGINE]
* Tiling is done by coordinates beyond the picture size with the repeat/mirror wrap of the header (+4, +5); there is no per-face texture matrix. [ENGINE]
* Pieces are ordered flat floors first, then the rest; one piece = one picture. A room with many materials = many pieces. [DOC]

## 6. Vertex colour use

* No Mercy's own close-scene pieces carry vertex bytes up to 223-255; other games' stage pieces came in as grey 73 and looked too
  dark under the entrance light, so they were lifted to 200. The scene light "eases to neutral grey", so vertex values are the lighting. [DOC: `arenas_entrance.py`, `EFFECTS_REFERENCE.md §3`]
* Per-room usage (flat grey versus gradients) is in `vertex_colors/*.csv` [MEASURED].

## 7. Animated parts and breaks

Pool hall and locker room have break pieces (areas 21 and 24). Their definitions (mesh ids, palette ids, count, rotation float at
`0x2684`) are exported as ordinary pieces with `group` = `break` / `single` / `animated_*`; the motion itself is code
(`update_closeup_scene`) and is **not** exported. A new set cannot assume the same motion. [ENGINE]

## 8. Rules for ChatGPT-made originals (checklist)

1. Original design, original textures: do not trace or copy the reference pieces; use them for **proportion, polygon budget, texture
   resolution, palette size and material style only**.
2. One object = one piece ≤ 127 vertices and ≤ 255 triangles; flat shading, low-poly, no smoothing groups, no normal maps.
3. Textures: the reference resolution (64 × 64 unless the room's numbers say otherwise), ≤ 16 colours, hard pixel edges, no filtering, no gradients beyond the 16 colours.
4. Units = game units, Y up, floor at y = 0; keep the room inside the room's mark space (section 2) and its measured bounding box.
5. Vertex colours as the references show (flat per piece or the reference's range); no baked lighting beyond that.
6. Name pieces by object (`floor`, `wall_01`, `door`, `locker`, …) and give each its own texture.
7. Anything in sections 1-7 marked UNVERIFIED stays a risk until the loader (M5.2) is tested in the game.

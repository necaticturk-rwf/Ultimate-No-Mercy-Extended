# Custom Environments: Feasibility

Can NMU add new cutscene environments, or modify the existing ones, in Ultimate No Mercy 0.87.0? The first target
is a **Commissioner's Office** in the original WWF No Mercy low-poly style. Tags: see
[README.md](README.md#classification-legend).

## 1. What a scene environment is made of

A backstage "place" is four things, all from ROM data except where the mod already overrides them:

| Part | Where | Source | Tag |
|---|---|---|---|
| **Geometry and textures** | The "other scene" tables indexed by `stage − 10` (backstage sets 20–24 = indices 10–14): piece lists `0x80052280` / `0x800522BC`, palettes `0x800522F8`, counts `0x80052334`, extra list `0x80052354`, animated pieces, single models, and the set's place `0x80050690 + 16 i` | `mod/src/arena_entrance.c:3-9`, `19-23`; `mod/src/arena.c:330-341` | SOURCE VERIFIED |
| **Stage ID lookup** | `scene_stage_by_scene` (`0x80125870`, 28 bytes) | `lifted.cpp:12075`, `136518` | SOURCE VERIFIED |
| **Character positions** | Marks in `0x801259AC` (99 × 8 bytes) | `lifted.cpp:12087`, `134375-134389` | SOURCE VERIFIED |
| **Camera shots** | Moves in `0x80124148` (8-byte entries pointing at six paths) | `lifted.cpp:12041`, `68310` | SOURCE VERIFIED |

Plus the compiler's knowledge of the place: name, spots, doors and shot choices (`storyc.py:59-89`).

## 2. Precedent: the mod already replaces "other scene" geometry

The arcade arenas (ported from WCW/nWo Revenge and WrestleMania 2000) give each arena its **own entrance
close-up scene** without writing the game's tables:

* The close-scene code was patched to read its tables through a pointer, `arena_close`. While an arcade arena's
  close-up is built, `arena_close` points at that arena's own data block; otherwise at the game's
  (`arena.c:13-14`, `52`, `365-379`). **[SOURCE VERIFIED]**
* `arena_entrance_fill` fills every per-index table of the block from generated geometry
  (`arena_entrance.c:25` on; generator `mod/gen/arenas_entrance.py`). **[SOURCE VERIFIED]**
* A **game** arena can get extra pieces the same way (`game_close_block`, Survivor Series' Titantron,
  `arena.c:330-363`). **[SOURCE VERIFIED]**
* Geometry comes from AKI-format meshes (the Revenge and WM2000 sets) packed as **mod-added files**; up to 392 parts
  (`arenas_entrance.py` docstring). **[DOCUMENTED]**

The backstage sets use **the same tables** at indices 10–14 (`arena.c:4-6`: "10 and up are its backstage scenes";
`arena_scene` handles `s ≥ 10`). The redirection code today only swaps blocks for the venue's own index
(`arena.c:366-370`). Extending it to a backstage index is a code change of the same kind. **[SOURCE VERIFIED]
mechanism, [REQUIRES IN-GAME TEST] for indices 10–14.**

## 3. Options for a Commissioner's Office

### Option A — Re-dress an existing backstage set (recommended)

Pick the backstage set whose marks and shots suit an office (likely the **hall** for a door entrance and two facing
spots, or the **locker room** for eight spots). While a story asks for the office, point `arena_close` at a mod
block whose index-10–14 entries hold the office's own meshes, palettes and counts. The marks, shots and doors stay
the original set's.

| Aspect | Assessment |
|---|---|
| Engine changes | None. Mod change in `arena.c` (choose the block for a backstage index) and a trigger (a story flag or a new place alias) |
| Compiler changes | A place alias, for example `"office"` → place 1 plus a flag in the pack |
| Assets | New low-poly meshes and 16-colour 64 × 64 textures (§5) |
| Risk | Low to medium: same code path as the arena close-ups, which ship |
| Constraint | The room must fit the original set's marks and camera paths: furniture placed so that spots and shots still make sense |
| Effort | Medium (a few sessions of code + the art) |
| Tag | REQUIRES IN-GAME TEST (backstage indices); mechanism SOURCE VERIFIED |

### Option B — Re-dress plus custom marks and custom camera positions

> **Superseded (2026-12-15).** Custom positions and cameras no longer need engine patches. A separate add-on mod
> writes the characters' place slots and the scene camera (RESEARCH_REPORT §7.3, priorities 1–4), so a room's spots
> and shots are not tied to the base set. The re-dress itself (Option A) needs a delivery route: its redirection
> lives in the main mod, which cannot be rebuilt here (§7.1, priority 6).


Option A, plus:

* **Marks:** story.c already rewrites ovl_b tables while a story runs (scripts; five animation entries) and restores
  them (`story.c:346-362`, `411-420`). The same could write office-specific marks into mark slots, either the set's
  own (restored on stop) or marks no place uses (the 43 unattributed marks are **not proven unused**: LOCATION §4.2).
* **Cameras:** `story_cam_cut` gives any eye / look point (CAMERA §8). A new scene op would expose it.

| Aspect | Assessment |
|---|---|
| Engine changes | None |
| Risk | Medium: overwriting marks other scenes may use (must be restored) |
| Effort | Medium-high |
| Tag | SOURCE VERIFIED mechanisms, REQUIRES IN-GAME TEST |

### Option C — Overlay props onto an existing set

Draw additional models (a desk, a chair, wall panels, a WWF logo) on top of an existing set from mod code, the way
`announce.c` draws JR and King and `tron.c` draws the arena screen video. The hooks on the scene draw
(`func_800028B4` → native `arcade_scene.cpp`, with `tron_scene_begin` / `draw_scene_end` around it,
`hooks_recomp.c:70-92`) are the insertion point.

| Aspect | Assessment |
|---|---|
| Engine changes | None |
| Risk | Medium: the game draws props by distance without a depth buffer between them (`mod/README.txt:328-333`; `announce.c` needed its own depth buffer) |
| Effort | Medium-high |
| Tag | SOURCE VERIFIED precedent, UNKNOWN effort for a whole room |

### Option D — A brand-new stage ID (25 or above)

| Obstacle | Source |
|---|---|
| `set_scene_stage` treats stage ≥ 25 as "no scene" | `lifted.cpp:136521-136527` |
| The crash-guard hook drops stage ≥ 25 builds on purpose (a 255 there crashed) | `hooks_recomp.c:95-114` |
| `scene_stage_by_scene` has 28 entries and all scene indices 0–25 are in use (0–5 places, 6–15 stages, 16–25 rings); 26–27 unknown | `lifted.cpp:12075`; LOCATION §1 |
| The close-scene tables have 15 entries (`close_entries[]` sizes) | `arena.c:338-341` |
| The PLACE command's scene index comes from a 4-bit nibble (0–15) | `lifted.cpp:134891-134911` |
| The parts array and other per-stage arrays are sized for the existing stages | `arena.c:45-49`, `72` |

**[NOT SUPPORTED]** without engine-level patches in several places. Not recommended for Phase 2.

### Option E — Replace a set globally

Replace a backstage set's files for every story and the game's own Story Mode. User arena folders cannot do this:
"Only the mod's added files can be replaced, not the original cartridge's" (`exe/.../main/arcade_arenas.cpp:14-15`).
**[NOT SUPPORTED]** by existing tools; possible with Option A's redirection made unconditional (not recommended:
changes the original game's stories).

## 4. Recommendation

1. **Prototype (roadmap priority 6, RESEARCH_REPORT §7.3):** Option A on one set, with a placeholder mesh (a coloured box room) to prove the
   redirection on a backstage index and that marks and shots still work.
2. **Then** real office art in the No Mercy style.
3. **Then** Option B's custom marks and camera positions, once the mark coordinates of the chosen set are dumped
   (TEST_PLAN T-LOC-01).
4. Option C only for small additions (a logo on a wall, a title belt on a desk).

## 5. Asset requirements for the No Mercy look

| Item | Requirement | Source | Tag |
|---|---|---|---|
| Mesh | AKI mesh blocks (vertex count `d[1] & 0x7F`, 8-byte vertices with colour bytes), the format of the existing sets | `mod/gen/arenas*.py`; `arenas_entrance.py` | DOCUMENTED (partial spec) |
| Texture | 64 × 64 at 4 bits a pixel (8-byte header + 2,048 bytes) with a 16-colour RGBA5551 palette (32 bytes) | `tools/arena_folder.py:13-15` | DOCUMENTED |
| Lighting | Vertex colours (the scene light only eases to neutral grey; EFFECTS §3) | `lifted.cpp:136794-136806` | SOURCE VERIFIED |
| Draw order | No depth buffer between pieces: pieces are drawn in list order, flat floor pieces first | `arenas_entrance.py` docstring | DOCUMENTED |
| Units | Same as the arenas (Revenge = No Mercy units) | `arenas_entrance.py` docstring | DOCUMENTED |
| Packing | Mod-added files in the content pack, by generated headers (`arena_*_files.h`) | `arena.c:24-31` | SOURCE VERIFIED |

A full specification of the mesh format is **not** in this research. The generators in `mod/gen/arenas*.py` and the
importer in `exe/WWFNoMercyRecomp/src/romimport/ri_wmmesh.cpp` are where to derive it in Phase 2. **[UNKNOWN]** in
detail.

### Licensing and policy

* Original art made for NMU is fine to ship as NMU's own. Extracted game assets must not be redistributed
  (`importer-research/README.md`: "do not imply permission to redistribute the source game's assets").
  **[DOCUMENTED]**
* The upstream story upgrade had a "no new assets" rule (`STORY_UPGRADE_TASK.md:21-24`). That was the original
  developer's scope decision, not a technical limit. NMU's project can decide differently. **[DOCUMENTED]**

## 6. Modifying existing environments (summary)

| Change | Route | Tag |
|---|---|---|
| Use another arena's stage as a backdrop | Raw place 9–15 | REQUIRES IN-GAME TEST |
| Hold a match in a backstage set | `"location"` (pool hall, parking lot, boiler room) | DOCUMENTED |
| Re-texture one set for one story | Option A | REQUIRES IN-GAME TEST |
| Move a character spot | Option B (marks) | REQUIRES IN-GAME TEST |
| New camera angles in an existing set | `story_cam_cut` exposure | SOURCE VERIFIED mechanism |
| Change lighting colour | Mod change to the scene light target | UNKNOWN |

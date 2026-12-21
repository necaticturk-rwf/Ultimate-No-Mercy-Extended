# NMU Asset Smoke Test: implementation report (M5.2.3A)

**Status: STATIC + BUILD CHECKS ONLY. NOTHING IS VERIFIED IN THE GAME.** No runtime feature here is VERIFIED or APPROVED; that is for the
in-game test (`RUNTIME_TEST_CHECKLIST_TR.md`). Official status: *M5.2.2 STATIC VALIDATED / RUNTIME VERIFICATION PENDING*;
*M5.2.3A BUILT, STATIC-TESTED, AWAITING IN-GAME TEST*.

Scope kept: not the Custom Environment Loader, no new stage ID, no collision, no breakable or animated objects, no sound, no new Directing
feature, no change to the main mod, the Directing add-on 0.7.0, the ROM, the saves, the approved story JSONs or the 93 original stories.

## 1. The `arena_close` question (asked first)

The request: check from the existing code whether the `arena_close` pointer approach can add a temporary model without harming the stock
environment data, and if it is unsafe or unreachable, evaluate another safe method, else stop with a blocker report.

| Question | Finding (source) |
|---|---|
| What is `arena_close`? | A global of the **main mod** (`mod/src/arena.c`), read by the program's patched copies of `build_closeup_scene` / `free_closeup_scene` (`lifted_changed.inc`: `lift_mod_address(0, 0x12EDA4)`). Default = the game's own tables (`G_LISTS` 0x80050000). |
| What do the tables hold? | **File numbers**: `s16` mesh files, `u16` palette files, texture = palette + 1, read through the file system (`load_mesh` → `read_file`). |
| Who serves a file past the game's own? | Only the main mod (`mod/src/files.c`, `ext_file`: IDs >= 0x4C03). |
| Can an add-on set `arena_close` or serve a file? | **No.** An add-on only hooks the compiled-in places and calls game functions; it cannot register files or write the main mod's global, and the main mod cannot be rebuilt without the ROM (`RESEARCH_REPORT.md` 7.1). |
| Would a table write be safe even so? | No: it would need a file number the add-on cannot serve, and writing the game's tables is exactly what "not harming the stock data" forbids. |

**Result: `arena_close` redirection is not reachable from an add-on. It was not forced.** This is a blocker for *that* route only. The safe alternative
that the code does allow, and that is implemented here:

> The add-on builds its **own** bones and parts on the game's heap from embedded bytes, with the same calls the game's own `build_closeup_scene`
> makes for a single-model piece, and removes them the way the main mod's `announce.c` removes its models. It never writes any of the game's
> tables, so **there is no original pointer to restore**; "restoring" is checked as: the room's main node bone (six words) is unchanged.

The only game state it writes outside its own memory is the frame draw list (adds its objects, removes exactly those) and two scene-record
pool entries per part (the pool is reset by the game's own `start_graphics`).

## 2. How it works (`src/nmu_asset_smoke.c`)

* **Separate, default-OFF feature**: its own add-on `nmu_asset_smoke` (one file, `nmu_asset_smoke.nrm`), not installed unless the .bat is run;
  `6 - Remove` deletes it. Seven compiled files, one installed at a time: `off`, `single_{std,nolook,rgb200}`, `full_{std,nolook,rgb200}`.
* **Hooks** (both compiled into 0.87.0; checked by `tools/check.py` against `lifted_changed.inc`): `func_8010DD38` entry (build_pending_scene_stage,
  once per story-scene frame: counts settled frames and builds) and `func_800012B0` (the game's frame: detects the room going away, hides,
  removes, frees, follows the room's hidden bit).
* **The room is "up"** when `close_scene_built` (0x8007D797) is set, `closeup_scene_index` (0x80083FDE) is 14 and `scene_stage` (0x8015C8E0) is 24;
  **ready** when also `stage_pending` (0x8015CCD4) is 0 and `built_stage` (0x8015CD30) is 24. A build starts after 3 ready story-scene frames.
* **Build, per part** (mirrors `lifted.cpp`; the file read of `load_mesh` replaced by a copy into `mesh_file_buffer` 0x800698F0):
  1. `set_up_bone` (func_8000C548: `init_bone` + `clear_part`) with kind `(venue_mode == 1) * 4 | 0x80` (hidden until complete) at the desk's origin;
  2. mesh header → part fields (`flag_6` = WM_LOOK bit, point/triangle counts, group sizes) exactly as `load_mesh` stores them;
  3. `allocate_part_buffers(part, points, triangles, 0x18)` (func_8000C314, one heap block), `convert_mesh_points`, `write_mesh_triangle_list`,
     `write_part_palette_commands`;
  4. `set_up_bone_part`'s tail: bone +0x1A, +0xC, `give_bone_draw_object`, draw object flags 1, mesh, point count, first point, command pointer,
     depth bias 20.0 (a single model's value in `build_closeup_scene`), `add_to_draw_list_once`;
  5. `set_part_picture`'s steps: picture = a 0x808-byte heap block holding the converter's texture file, palette = a 32-byte block holding its palette file
     (separate blocks per part, as the game frees them), greyscale mode honoured, `write_part_texture_commands`.
* **Order**: FULL builds the seven parts in `scene_layout.json`'s `part_order`; draw-list order = that order (appended after the room's own entries).
* **Guards before building** (refuse and log, never partly build): free heap >= 64 KB, scene records and draw-list entries with 16 spare, every mesh <= 0x600
  bytes (the game's buffer), counts match the data. A failed allocation or part frees everything allocated, removes its draw entries and **falls back to
  the stock room** (log `FALLBACK`), latched until the room goes away (no retry loop).
* **Teardown**: when the room is no longer up: bones hidden, draw entries removed (list compacted), then `FREE_AFTER = 6` frame-hook calls later the
  heap blocks are freed once; draw objects are **never** freed or written after the pool might be reset. If the memory is no longer ours (pool reset by
  `start_graphics`, heap reused) the add-on frees nothing blindly, writes nothing, and logs `ABANDONED` (an accepted leak).
* **Follows the room**: the room's main-node hidden bit (0x8007D7C8, set by `show_closeup_scene`) is copied onto the desk's bones each change.

Per entry the cost is: FULL 2 + 21 heap blocks (~21 KB), 7 scene records, 7 draw-list slots (the records stay used until `start_graphics`; the guard
refuses long before the pool of 3372 is empty: the host test enters and exits the room 478 times in FULL before it refuses).

## 3. Placement (documented coordinates and reasons)

All parts share one translation (the desk's origin: middle of its footprint, on the floor) = **(150, 0, 60)**; no per-part recentring or scaling; no rotation.
`SMOKE_X/Y/Z` in the source; the units are those of the converter (scale 6, offset 0) and of `data/backstage_geometry.json` (mark space).

| Part | Local bounds (scene_layout.json) | World bounds |
|---|---|---|
| desk_desktop | x +-132, y 84..96, z +-72 | x 18..282, y 84..96, z -12..132 |
| desk_left_pedestal (SINGLE) | x -120..-66, y 6..78, z +-54 | x 30..84, y 6..78, z 6..114 |

Reasons: the Locker Room's native marks are at z <= -85 or (0, 0, 225) (marks 38-48), so the desk's footprint (z -12..132) holds no native standing mark;
the native camera eyes (x -119..409, y 76..268, z -379..445) look at the middle of the room from all sides; SINGLE puts the pedestal exactly where it will
be in FULL. The stories keep Triple H 57 units from the desk's middle (z -45) and X-Pac at mark 46's row.

**Unverified placement assumption (the biggest open risk):** that mark space is also the frame the room's draw bones use. The room's main node is placed by
the scene's `place` record (`0x80050690 + 16*14`: x, y, z, turn) and its pieces get a turn rotation, so the desk could appear offset. The add-on therefore
logs (once, at build): the room main node's place (x, y, z), the raw words of the place record, and the on-screen wrestlers' x, y, z, so M5.2.3B can
correct the placement from the first run's numbers instead of guessing.

## 4. Native rendering parameters and the single-variable variants

| Variant | WM_LOOK (mesh byte 1 bit 7) | Vertex bytes 5-7 | Scale / offset / clamp |
|---|---|---|---|
| `std` (first test) | set | 255,255,255 | 6 / 0 / clamp-clamp |
| `nolook` | **cleared** | 255,255,255 | same |
| `rgb200` | set | **200,200,200** | same |

`tools/check.py` proves each variant differs from `std` in exactly that one setting (byte-level comparison of all seven meshes; textures and palettes
identical). Both together are never offered.

## 5. Runtime safety review (the requested list)

| Topic | What was done | Where checked |
|---|---|---|
| Pointer / buffer bounds | mesh <= 0x600 B; counts checked against the data; every game-function model checks its pointers lie inside a live heap block (points, commands, picture, palette) | host test B, every scenario |
| Alignment | all blocks from `heap_alloc` (16-byte units); data copied bytewise; the mesh file is padded to even length by the converter | host test model; converter round trip |
| Texture / palette references | one 0x808-B picture and one 32-B palette block per part; `write_part_texture_commands` reads the wrap and size bytes (6, 6) | host test B; converter tests |
| Group / mesh counts | one point group per part (group sizes byte 0), 24 points, 12 triangles; no game table or count is changed | host test B |
| Draw order | the converter's part order, appended to the draw list; the game has no depth buffer between pieces (painter's order, `LOCATION_REFERENCE.md`) | **in-game only** |
| Allocation ownership | the add-on owns exactly: 1 bones block, 1 parts block, 3 blocks per part; the draw objects belong to the scene record pool (never freed) | host test D, E, F |
| Scene unload | detected by polling (`free_closeup_scene` itself cannot be hooked); hide, remove from the draw list, free 6 frame-calls later | host test D, J |
| Restoring original pointers | nothing of the game's is written; a six-word fingerprint of the room's main node is compared at teardown (log `RESTORE CHECK`) | host test D; in-game log |
| Repeated entry / exit | 3,351 (SINGLE) and 478 (FULL) entries and exits in the host model: no leak, no double free, refusal at the pool margin | host test E |
| Double free / dangling pointer | every pointer cleared after its free; a free only while the bones/parts/blocks still hold what the add-on built; draw objects never touched after a pool reset | host test G, H |
| Failure -> stock room | allocation failing at each of the 23 / 5 allocation points: full clean-up, no leaked block, stock memory identical, fallback logged, no retry | host test F |

## 6. Log lines (one per transition, never per frame)

`[heap] first region: A KB free (largest B KB); second: C KB in use` with `C = 52000 + code`; `tools/decode_log.py` turns them into text (table inside).
Covers: mode and variant, native parameters, the room's stage and index (environment ID), placement, preflight numbers, each part built (vertices, triangles),
totals (7 meshes, 168 vertices, 84 triangles, 4 texture/palette pairs), heap and record use after, the room's place and wrestler positions, the desk
following the room's hide, teardown, frees, the restore check, refusals, fallbacks and abandonments.

## 7. Tests

| Kind | What | Result (this session) |
|---|---|---|
| Static | converter 67 checks (M5.2.2); `tools/check.py`: 7 add-on files each with exactly the two compiled-in hooks, one import, no replacement; variants differ by one setting; 168 / 84 / 4; stories compile identically with both game compilers, only POS/CAM/GLIDE, eyes inside the room's native range | PASS (see `docs/validation/`) |
| Build | `build.sh`: zig 0.14.0 + ld.lld + the repository's RecompModTool, `-Werror`, no data relocations (no pointer tables; `-fno-jump-tables`) | seven files built |
| Simulation | `test/host_test.c` on a model of the heap, the scene record pool, the draw list and the eight game functions called: 3 modes, scenarios A-K | PASS |
| Windows | `tools/test_windows.py`: the .bat files with a stand-in game folder (CI, windows-2022) | see `docs/validation/` |
| **In game** | **nothing** | **pending: the user's test** |

What the simulation does **not** show: that the real functions accept the data (they were not run), what anything looks like, the draw order, the real
frame relation of the desk to the room, the real timing of the graphics thread, or whether another mod's hook interacts.

## 8. Known risks

1. Placement frame (section 3). 2. The graphics thread reading the draw list while the add-on edits it (the main mod's announcer does the same;
`FREE_AFTER` leaves 6 frames before any free). 3. A crash inside a game function given hand-built parts (the M4.5 extra wrestlers crashed at first for
related reasons; the add-on is built to log and stop at the first failing step, and the log lines are flushed at once). 4. WM_LOOK and the vertex bytes
(the combiner's use of them for this asset is the open question the variants answer). 5. Painter's-order artifacts between the seven pieces and the room.
6. A scene record per part is held until `start_graphics`. 7. Compatibility with the Directing add-on hooking the same function (both hooks run; neither
touches the other's data).

## 9. Files

`nmu-lab/asset-smoke/`: `src/nmu_asset_smoke.c`, `tools/{gen_data,check,decode_log,make_stories,package,test_windows}.py`, `build.sh`, `mod.template.toml`,
`test/{host_test.c,run_host_test.sh}`, `windows/` (.bat and helper), `stories/` (3), `docs/`. The pilot's source (text OBJ/MTL, indexed PNGs, manifests) is in
`nmu-lab/original-asset-converter/pilot/`: an original asset, **not game data**; the converted binaries are generated, never committed.
CI: `.github/workflows/nmu-asset-smoke.yml`.

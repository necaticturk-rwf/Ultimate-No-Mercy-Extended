# Location Reference

Every place a Story Mode scene can be set in Ultimate No Mercy 0.87.0, how places become loaded 3D sets, the
character positions (marks), doors and orientations, and what is known about the sets' model data.
Tags: see [README.md](README.md#classification-legend).

> **Update after snapshot 1 (2026-12-15):** all 99 marks and the scene stage lookup were read from the running game.
> * Facing is **4096 per turn**, direction `(x, z) = (sin, cos)`.
> * Raw places 9–15 are the stage sets of venues 3–9 (stages 13–19).
> * New useful marks:
>   * 11 / 12, a close face-off;
>   * 24 → 28, a walk path along the ropes;
>   * 29–32, a line-up;
>   * 82 / 83, the corners;
>   * 98, likely a hiding place.
>
> See [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md) §6–§7.

## 1. Three layers: place → scene index → stage

```
PLACE command 0x1P      →  scene index           →  stage ID (set to build)
(run_scene_commands)       (0..27)                    scene_stage_by_scene[scene], ovl_b 0x80125870 (28 bytes)
```

* `run_scene_commands` turns P into a scene index (`lifted.cpp:134891-134911`). **[SOURCE VERIFIED]**
* `set_scene_stage(scene)` (`lifted.cpp:136509-136528`) hides the arena and the close-up scene, reads
  `stage = scene_stage_by_scene[scene]`, and when the stage is below 25 and differs from the one built, resets the
  effects, puts the letterbox bars to full (`intro_set = 0x3FF`) and marks the build pending. A stage of 25 or more is
  "nothing" (255 means "no scene"). **[SOURCE VERIFIED]**
* The pending build runs through `func_8010DD38` → `func_8001B3E4(stage)`. Stage IDs 0–9 are the ten ring venues;
  10 and up are "other scenes", index `stage − 10` in the close-scene tables at `0x80052280`…
  (`mod/src/arena.c:4-6`, `365-379`; `mod/src/arena_entrance.c:3-9`). **[SOURCE VERIFIED]**

## 2. Places available to story JSON

From `mod/gen/storyc.py:59-66` (identical in `arcade_stories.cpp:93-100`) and `mod/stories/README.md:267-280`.

| P | JSON name(s) | Scene index | Stage | Spots (`at` 1, 2, …) → marks | Doors (mark) | Tag |
|---|---|---|---|---|---|---|
| 0 | (`narrate`) | 0 | (black: narration only) | — | — | SOURCE VERIFIED |
| 1 | `hall`, `hallway` | 1 | 20 | 59, 60, 62, 64, 65, 63 | 55, 57 | DOCUMENTED (stage: STORY_NOTES) |
| 2 | `locker room`, `dressing room` | 2 | 24 | 38, 39, 40, 44, 45, 46, 47, 48 | — | DOCUMENTED |
| 3 | `boiler room` | 3 | 23 | 77, 79, 76, 78 | — | DOCUMENTED |
| 4 | `pool hall`, `sports lounge`, `bar` | 4 | 21 | 51, 52, 49, 50, 53, 54 | — | DOCUMENTED |
| 5 | `parking lot`, `garage` | 5 | 22 | 66, 67, 69, 68, 70, 72 | 70, 72, 74 | DOCUMENTED |
| 6 | `stage`, `entrance`, `ramp` | venue + 6 | the venue's stage set | 33, 34, 35, 36, 37 | — | SOURCE VERIFIED (index) |
| 7 | `ring` | venue + 0x10 | the venue's ring | 3, 4, 9, 1, 2, 5, 6, 7, 8, 10 | — | SOURCE VERIFIED (index) |
| 8 | (number `8` only) | venue + 0x10, `match_flags = 0x10000` | ring without the announce table (the cage flag) | as ring | — | SOURCE VERIFIED |

The stage numbers for places 1–5 (sets 20, 24, 23, 21, 22) are stated in `mod/STORY_NOTES.md:80-81` and
`storyc.py:57-58`. They come from the ROM table, which is not in the repository. **[DOCUMENTED]**

"Spots 1 and 2 face each other (the game's own most used pair)" (`mod/stories/README.md:279`). **[DOCUMENTED]**

## 3. Places reachable only with `raw`

`0x19` … `0x1F` (P = 9 … 15) are **not** rejected by the interpreter: `scene = P` (`lifted.cpp:134905-134906`).
Scene indices 6–15 are the venue stage sets (index = venue + 6), so P = 9 … 15 should load **the stage set of
venue P − 6 (venues 3 … 9) regardless of the match's venue**. **[SOURCE VERIFIED] (indexing), [REQUIRES IN-GAME
TEST] (contents)**

* Venues 0–2's stage sets cannot be reached this way. Index 6 + venue only reaches the *current* venue.
* Scene indices 16–25 (`venue + 0x10`, the rings) cannot be reached with a fixed P either.
* The marks and shots that fit a fixed venue stage are those of place 6 (marks 33–37). Not verified.
* The compiler's `place` accepts integers 1–8 only (`storyc.py:526-529`). Place 9–15 needs `raw`.

**Custom arenas** ("arenas of ours") play in venue byte `XARENA_BASE` and use their own data blocks
(`mod/src/arena.c:1-21`). Their stage close-ups are redirected while that arena is current
(`arena.c:365-370`). What place 6 shows inside a custom-arena story is **[DOCUMENTED]** as working for the Titantron
step (`STORY_UPGRADE_REPORT.md`: tron arenas). Raw places 9–15 inside a custom arena are **[UNKNOWN]**.

## 4. Marks (character positions)

The mark table is in ovl_b at `0x801259AC` (`scene_marks`): **99 marks (0–98), 8 bytes each: s16 x, s16 y, s16 z,
u16 facing**. `put_scene_slot_on_mark` copies one into a scene slot (`0x8015C850` + slot × 16: float x, y, z,
s32 facing; slots 0–3 = actors, 4–7 = their walk targets) (`lifted.cpp:134371-134389`). **[SOURCE VERIFIED]**

The coordinates are ROM data and are not in the repository. **[UNKNOWN]** until dumped (TEST_PLAN T-LOC-01).

### 4.1 Marks by place (from the compiler tables)

| Place | Spots | Doors and walk ends | Other marks the compiler knows | Tag |
|---|---|---|---|---|
| Hall | 59, 60, 62, 64, 65, 63 | 55 → 56, 57 → 58 | — | DOCUMENTED |
| Locker room | 38, 39, 40, 44, 45, 46, 47, 48 | — | 42 (has a close shot) | DOCUMENTED |
| Boiler room | 77, 79, 76, 78 | — | — | DOCUMENTED |
| Pool hall | 51, 52, 49, 50, 53, 54 | — | — | DOCUMENTED |
| Parking lot | 66, 67, 69, 68, 70, 72 | 70 → 71, 72 → 73, 74 → 75 ("walks out") | — | DOCUMENTED |
| Stage | 33, 34, 35, 36, 37 | — | 0 (has a close shot) | DOCUMENTED |
| Ring | 3, 4, 9, 1, 2, 5, 6, 7, 8, 10 | — | 28 (has a close shot) | DOCUMENTED |

A walk from mark M ends on M + 1 (`storyc.py:66` comment, and the interpreter, `lifted.cpp:135013`).
**[SOURCE VERIFIED]**

### 4.2 Marks with no known owner

**11–27, 29–32, 41, 43, 61, 80–98** (43 marks). JSON accepts any mark 0–98 through `"mark"` on a cast entry or a
`who` step (`storyc.py:283-285`; walk 0–97: `storyc.py:443`). The README does not document `"mark"`; the schema has
it (`mod/stories/story.schema.json`). **[SOURCE VERIFIED]**

By number range, 41 and 43 sit among the locker-room marks, 61 among the hall marks, and 11–32 between the ring and the
stage. 80–98 follow the boiler room and may belong to the game's own story scenes, victory scenes or other sets.
That is an inference only. **[UNKNOWN]**

**Snapshot 1** gives the coordinates of all of them (SNAPSHOT_1_FINDINGS §6). 11–32 and 80–97 are at ring height,
and 13–23 are 2000 away. 98 is at (0, 1000, −5000). 41 and 43 are locker-room positions and 61 a hall position.
**[SNAPSHOT 1]** Visual check of the useful ones: LAB F02, F06, F07.

A mark used in the wrong place puts the actor at that mark's coordinates in the current set: possibly inside a wall
or off-camera. Harmless to the game, but the look is unknown. **[REQUIRES IN-GAME TEST]**

### 4.3 A second, different mark table

`place_actor_on_mark` (N64 `0x8010F5C0`, `lifted.cpp:141532`) places scene actors from **another** 8-byte table at
`0x8012E060` (`actor_mark_table`: s16 x, s16 z, u16 facing; y = 90 inside the ring). It serves the entrance and
after-match paths, not the story `0x2A` command. **[SOURCE VERIFIED]** Do not confuse the two tables.

## 5. Orientations

* An actor's facing is the mark's u16 facing. There is no separate facing parameter or turn command.
  **[SOURCE VERIFIED]**
* The unit of facing is **4096 per turn**. All 99 stock marks are multiples of 512 (45°). Direction:
  `(x, z) = (sin θ, cos θ)`. This is inferred from the marks: facing spots, door starts facing door ends, and the
  24 → 28 path. **[SNAPSHOT 1]**
* Practical rule: choose the spot whose facing you want. Spots 1 and 2 face each other in every place
  (**[DOCUMENTED]**).

## 6. Camera presets per place

See [CAMERA_REFERENCE.md §3](CAMERA_REFERENCE.md#3-shot-ids-known-from-the-repository) for every shot ID by
place. In short: each place has close shots for its main spots, a two-shot for spots 1 + 2, a default shot for
one, two and three or more actors, and door shots in the hall and parking lot. **[DOCUMENTED]**

## 7. Environment loading and model formats

| Topic | Finding | Source | Tag |
|---|---|---|---|
| Who builds a set | `func_8010DD38` (build pending scene stage) → `func_8001B3E4(stage)` → `func_8001F2D8` / `func_80020B58` | `hooks_recomp.c:95-114`; `arena_entrance.c:3-9` | SOURCE VERIFIED |
| Per-set tables | Indexed by `i = stage − 10`: main piece list A `0x80052280`, list B `0x800522BC`, palettes `0x800522F8`, count `0x80052334`, extra list `0x80052354`, animated pieces `0x80052738` / `0x800527CC`, single models `0x80052518`, more `0x800525B0`, place `0x80050690 + 16 i` (x, y, z, turn) | `arena_entrance.c:6-9`, `19-23`; `arena.c:330-341` | SOURCE VERIFIED |
| Table size | 15 entries (indices 0–9 venue close-ups, 10–14 backstage sets 20–24). Every table the close-scene code reads by index is listed in `close_entries[]`. | `arena.c:338-341` | SOURCE VERIFIED |
| Parts capacity | 392 parts of `0x34` bytes (`0x8007D890` …) | `mod/gen/arenas_entrance.py` docstring | DOCUMENTED |
| Mesh format | AKI mesh: vertex count in `d[1] & 0x7F`, 8-byte vertices with colour bytes; no depth buffer between pieces (drawn in list order) | `mod/gen/arenas*.py`; `arenas_entrance.py` docstring | DOCUMENTED (partial) |
| Textures | 16-colour palette (RGBA5551, 32 bytes) + 64 × 64 picture at 4 bits a pixel (8-byte header + 2048 bytes) | `tools/arena_folder.py:13-15` | DOCUMENTED |
| Units | Revenge's and No Mercy's arena units are the same | `arenas_entrance.py` docstring | DOCUMENTED |
| Redirection precedent | The mod already swaps the per-index tables for venue close-ups by pointing the patched code at its own data block (`arena_close`) — the game's tables are never written | `arena.c:13-14`, `365-379`; `arena_entrance.c:11-14` | SOURCE VERIFIED |
| Arena folders | User arena folders replace files by ID, but "only the mod's added files can be replaced, not the original cartridge's" | `exe/.../main/arcade_arenas.cpp:9-15` | SOURCE VERIFIED |

## 8. Locations of matches (not scenes)

A story match can also be held backstage: `"location"` → node byte with bit 7 (`LOCATIONS`:
ring `0x50`, pool hall `0x90`, parking lot `0xA0`, boiler room `0xB0`; `storyc.py:54`). These are the game's own
backstage brawls. **[SOURCE VERIFIED]** (compiler), **[DOCUMENTED]** (works: STORY_UPGRADE_REPORT).

## 9. Adding or modifying environments

Summary (details in [CUSTOM_ENVIRONMENTS_FEASIBILITY.md](CUSTOM_ENVIRONMENTS_FEASIBILITY.md)):

| Goal | Feasibility | Tag |
|---|---|---|
| Use another venue's stage set as a backdrop | Raw place 9–15 | REQUIRES IN-GAME TEST |
| Re-texture or re-dress one backstage set for one story | Redirect index 10–14 tables to a mod block (like `arena_close`) | REQUIRES IN-GAME TEST (mechanism SOURCE VERIFIED) |
| Add new marks for a set | Overwrite unused marks at runtime (story.c already rewrites ovl_b tables) | UNKNOWN (which marks are free) |
| A brand-new stage ID 25+ | Many fixed-size tables and a crash guard assume < 25 | NOT SUPPORTED without major work |

## 10. Open questions

| # | Question | Test |
|---|---|---|
| L1 | Coordinates and facing of marks 0–98 | T-LOC-01: **answered** (snapshot 1) |
| L2 | `scene_stage_by_scene[0..27]` | T-LOC-01: **answered** (snapshot 1) |
| L3 | What raw places 9–15 show | T-LOC-02: stage sets of venues 3–9 by the table; look: LAB X01 (one is enough) |
| L4 | Owners of the 43 unattributed marks | T-LOC-03: coordinates known; useful ones checked by LAB F02, F06, F07 |
| L5 | Facing units | T-LOC-01: **answered** (4096 per turn) |

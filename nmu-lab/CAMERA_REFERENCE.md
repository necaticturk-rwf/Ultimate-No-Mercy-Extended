# Camera Reference

How the Story Mode scene camera works in Ultimate No Mercy 0.87.0, every shot ID known from the repository,
and what it would take to get custom camera positions. Tags: see [README.md](README.md#classification-legend).

> **Update after snapshot 1 (2026-12-15):** the move table `0x80124148` was read from the running game.
> * All 44 documented shots are in it. The table shows whether each one is a cut or a glide, and how long it is.
> * It also holds **37 more scene moves from page `0x37`** that no compiler uses: 56, 62, 64, 66, 68–70, 72, 80, 85,
>   88, 90–92, 95, 100, 102, 104, 105, 110, 116 and 121–136.
>
> Full list: [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md) §4. What they show is tested by LAB F08–F10.

## 1. Architecture

The scene camera is the **front-end ("menu") camera**, not the match camera. **[SOURCE VERIFIED]**

| Piece | Address / function | Source |
|---|---|---|
| Table of camera moves in use | pointer at `0x80104470` (`menu_camera_moves`) | `lifted.cpp:11492-11493` |
| The scene overlay's own move table | `0x80124148` (`scene_camera_moves`, ovl_b), installed by `start_scene_overlay` (N64 `0x80106804`) | `lifted.cpp:12041`, `114683-114694` |
| One move | 8 bytes: `u32` pointer to six paths (x, y, z and three angles), `u16 from_page` at +4, `u16 to_page` at +6; the table ends with a 0 word | `lifted.cpp:68310` (`set_menu_camera_paths` header) |
| One path point | 4 bytes, the value as `s16` at its start | `lifted.cpp:68661-68733` (`select_menu_camera_move`) |
| Camera values | `0x80104540`: x, y, z, angle x, angle y, angle z | `lifted.cpp:68310`, `mod/src/story.c:729-735` |
| Start a move | `move_menu_camera(from, to)` (N64 `0x800E1DA8`) | `lifted.cpp:68752` |
| Cut to a move's end | `select_menu_camera_move(to)` (N64 `0x800E1C2C`) | `lifted.cpp:68661` |
| Per frame | `step_menu_camera` (N64 `0x800E1A54`) | `lifted.cpp:68574` |
| Look-at focus | `set_menu_camera_focus(x, y, z, reset)` (N64 `0x800E2120`) | `lifted.cpp:68988` |
| Matrix | `apply_menu_camera` (N64 `0x800E2388`, guPosition) | `lifted.cpp:69125` |

The same table serves the **intro, attract mode, entrances and scenes** (`start_scene_overlay` header,
`lifted.cpp:114679`). Scene shot IDs therefore share one number space with the overlay's other camera "pages".

## 2. The camera command

```
6M WW SSSS     M = actors to look at (bit 0 = actor 0 … bit 3 = actor 3), S = shot ID, WW = wait
```

`run_scene_commands` (`lifted.cpp:135033-135044`):

1. `reset_camera_shot_memory()`: clears the six path directions and sets the shot memory `0x800F5594 = -1`.
2. `scene_shot = M`, `camera_focus_blend = 0`, `scene_shot_camera_arg = S`.

Each frame `update_scene_view` (`lifted.cpp:136794`) calls `frame_scene_shot` (`lifted.cpp:136370`):

1. **First frame of the shot:** `move_menu_camera(0x37, S)`, `step_menu_camera(1)`, then marks the shot taken
   (`scene_shot |= 0x100`) (`lifted.cpp:136397-136401`).
2. **If M = 0:** no tracking. `camera_focus_blend = 0` and return (`lifted.cpp:136403-136406`).
3. **Otherwise** it averages a look point over the masked actors (`scene_look_point`, `lifted.cpp:74289`) and adds
   a height offset per animation (`anim_camera_height_offset`: table `0x80125980` indexed by bits 12–13 of the
   animation's flags, `lifted.cpp:136358-136364`). Bit `0x8000` of the animation's flags chooses whose
   position is used: clear = the scene actor's record (+140 height), set = the match wrestler record of the same
   slot (`0x80525570` + slot × `0xB24`, +50 height) (`lifted.cpp:136415-136417`; `scene_look_point` header,
   `lifted.cpp:74285`). The focus is passed to `set_menu_camera_focus` with a
   blend that rises by 1 a frame up to 256 (`lifted.cpp:136434-136442`).

**[SOURCE VERIFIED]**

### 2.1 How `move_menu_camera(0x37, S)` picks the motion

From `lifted.cpp:68752-68860`:

| Table holds | Result |
|---|---|
| a move `0x37 → S` | that move is played forward |
| only a move `S → 0x37` | that move is played backward |
| neither | **no move**: the camera stays where it was |
| a move whose first path has fewer than 4 points (and not 2) | `select_menu_camera_move(S)`: a **cut** to the last point of the last move ending on S |
| otherwise | a **glide** along fitted splines (`fit_path_spline`) |

**[SOURCE VERIFIED]** Which shots glide and which cut is ROM data. **[REQUIRES IN-GAME TEST]**

### 2.2 Waiting for the camera

`6M FF SSSS` waits until the move has finished (`move_menu_camera(-1, -1) == 0`), or until A. A number 1–254 waits
that many frames (`lifted.cpp:137247-137259`). **[SOURCE VERIFIED]** The compilers always emit wait 0 for camera
commands (`storyc.py:290-293`), so **glide-and-wait is not reachable from JSON** except with `raw`.

## 3. Shot IDs known from the repository

These IDs come from the compilers' tables (`mod/gen/storyc.py:67, 81-89, 120`; identical in
`arcade_stories.cpp:92-125`), which the original developer built from a rig survey
(`data\storyscenes\shots\sheet_r2_cams_*.png`, not in the repository). **[DOCUMENTED]**

All are scene-overlay moves played from page `0x37` (55). The "role" column says how the compiler uses them.

### Hall (place 1)

| Shot | Role |
|---|---|
| 79 | close on mark 59 (spot 1) or 56 (door 1 walk end) |
| 81 | close on mark 60 (spot 2) |
| 84 | close on mark 62 (spot 3) |
| 107 | close on mark 64 (spot 4) |
| 106 | close on mark 65 (spot 5); two-shot of marks 64 + 65 |
| 78 | two-shot of marks 59 + 60 (and 56 + 60) |
| 82 | default for one, two or more actors, and `"wide"` |
| 77 | door 1 (mark 55) as a man walks in |
| 83 | door 2 (mark 57) as a man walks in |

### Locker room (place 2)

| Shot | Role |
|---|---|
| 89 | close on mark 38 (spot 1) |
| 93 | close on mark 39 (spot 2) or mark 42 |
| 94 | close on mark 44 (spot 4); default for one actor; `"wide"` |
| 87 | two-shot of marks 38 + 39 |
| 96 | two-shot of marks 45 + 47 |
| 86 | default for two actors |

### Boiler room (place 3)

| Shot | Role |
|---|---|
| 119 | close on mark 77 (spot 1) |
| 118 | close on mark 79 (spot 2); two-shot 77 + 79; default for two |
| 120 | default for one actor; `"wide"` |

### Pool hall / sports lounge (place 4)

| Shot | Role |
|---|---|
| 99 | close on mark 51 (spot 1) |
| 101 | close on mark 52 (spot 2); two-shot 51 + 52; default for one or two |
| 97 | close on mark 50 (spot 4) |
| 103 | close on mark 53 (spot 5) |
| 98 | `"wide"` (three or more) |

### Parking lot / garage (place 5)

| Shot | Role |
|---|---|
| 111 | close on mark 66 (spot 1) or 71 (door 1 walk end) |
| 109 | close on mark 67 (spot 2) |
| 115 | close on mark 70 |
| 117 | two-shot 66 + 67 (and 67 + 71) |
| 108 | default for any count; `"wide"` |
| 112 | door 1 (mark 70) as a man walks in |
| 114 | door 2 (mark 72) |
| 113 | door 3 (mark 74, "walks out") |

### Stage / entrance (place 6)

| Shot | Role |
|---|---|
| 73 | close on mark 33 (spot 1) or mark 0 |
| 75 | close on mark 34 (spot 2) or mark 37 (spot 5) |
| 76 | two-shot 33 + 34; default for two |
| 74 | default for one; `"wide"` |

### Ring (places 7 and 8)

| Shot | Role |
|---|---|
| 67 | close on mark 3 (spot 1) or 7 (spot 8); also the announce-table fallback (`COMMENTARY_SHOT`) |
| 65 | close on mark 4 (spot 2) |
| 59 | close on mark 1 (spot 4) |
| 60 | close on mark 2 (spot 5) |
| 71 | close on mark 5 (spot 6) |
| 61 | close on mark 28 |
| 58 | two-shot 3 + 4 |
| 63 | default for one; `"wide"` |
| 57 | default for two |

### Other IDs

| Shot | Use | Source | Tag |
|---|---|---|---|
| `0x89` (137) | "Title on the line" card, before the entrances (`move_menu_camera(0x37, 0x89)`, sequence `0x2C`) | `lifted.cpp:138392` header | SOURCE VERIFIED |
| `0x37` (55) | The "from" page every scene shot starts from | `lifted.cpp:136398` | SOURCE VERIFIED |

**Total known scene shots: 44** (57–120, not contiguous: 57, 58, 59, 60, 61, 63, 65, 67, 71, 73–79, 81–84, 86,
87, 89, 93, 94, 96–99, 101, 103, 106–109, 111–115, 117–120).

Observed by number range (an inference, not evidence): ring 57–71, stage 73–76, hall 77–84 (plus 106/107), locker
room 86–96, pool hall 97–103, parking lot 108–117, boiler room 118–120. IDs inside these ranges
that the compilers never use (62, 64, 66, 68–70, 72, 80, 85, 88, 90–92, 95, 100, 102, 104, 105, 110, 116) **exist in the
table**, and so do 56 and 121–136 (snapshot 1, SNAPSHOT_1_FINDINGS §4). **[SNAPSHOT 1]** What they show and which
place each belongs to: **[REQUIRES IN-GAME TEST]** (LAB F08–F10).

**Do not sweep unknown numbers in the game.** The safe way is to dump the move table at `0x80124148` (see
TEST_PLAN T-CAM-01). An absent ID is harmless (no move), but a present one may be an entrance or attract-mode camera
aimed at a set that is not loaded.

## 4. Camera angles, distances and orientation

* Every scene shot is **six keyframed paths** (x, y, z, three angles) stored in ROM. The repository contains no
  coordinates for any of them. **[UNKNOWN]** (needs a dump).
* With a non-zero actor mask, the **orientation is overridden** by a look-at toward the actors' average position
  plus a per-animation height. The position still comes from the shot. **[SOURCE VERIFIED]**
* The projection is fixed in the game's camera set-up: `guPerspectiveF` with field of view 33.0, aspect 4/3, near 16,
  far 8192 (`libs/AkiMods/mods/camera/README.md`, "How it works", for No Mercy `func_8000E098`). **[DOCUMENTED]**
  There is no scene command for field of view or zoom. **[NOT SUPPORTED]**
  The scene camera uses it too: `apply_menu_camera` with `menu_camera_fov` 33 (`0x800F5590`). The picture is
  0.59 × the distance high and 0.79 × the distance wide. **[SOURCE VERIFIED, 2026-12-17]** (The comment at
  `mod/src/tron.c:801`, "1.96 x the distance", does not match it; milestone 1.1 used that figure and failed.)
* **The scene camera's x is the mirror of the scene marks' x.** `frame_scene_shot` aims the game's shots at minus
  each actor's x (`lifted.cpp`, `var_f24 -= sp10`); the camera table's close shots of the off-centre marks 4, 5 and
  7 fit only that way (snapshot 1); the M1.1 recording matches it. **[SOURCE VERIFIED + in-game evidence]**
* A standing wrestler is about 180 units tall (ring floor y 90): the game's close shots aim 146–167 above the floor,
  and the M1.1 recording's known shots agree. **[estimate from evidence]**
* The arena-entrance close-up camera sits at about (±215, 320, −1120) looking at the origin
  (`mod/gen/arenas_entrance.py`, docstring). This is the entrance close-up, not a backstage scene. **[DOCUMENTED]**

## 5. Targeting

| Mask M | Behaviour | Tag |
|---|---|---|
| 0 | Pure shot. Position **and** angles from the move. Nothing tracks. | SOURCE VERIFIED |
| one bit | The camera turns to that actor's look point (+ animation height) | SOURCE VERIFIED |
| several bits | The average of those actors' look points | SOURCE VERIFIED |
| bits 4–7 | Ignored: the loop checks bits 0–3 only (`lifted.cpp:136411-136431`) | SOURCE VERIFIED |

The compilers always set M to the actors being framed (`storyc.py:290-293`). **A locked, non-tracking shot
(M = 0) is only reachable with `raw`.**

## 6. Movement and transitions

| Want | Engine support | Tag |
|---|---|---|
| Hard cut to a shot | Yes: a move with a short first path, or a new `0x6M` after the previous move finished | SOURCE VERIFIED (which shots cut: REQUIRES IN-GAME TEST) |
| Glide between two framings | Yes, if the table has a spline move `0x37 → S` | SOURCE VERIFIED / REQUIRES IN-GAME TEST |
| Glide from shot A directly to shot B | No: every scene move starts from page `0x37` | SOURCE VERIFIED |
| Slow pan or dolly at a chosen speed | No: the path timing is ROM data | NOT SUPPORTED |
| Smooth re-aim between actors | Yes: changing the mask re-blends the focus over up to 256 frames | SOURCE VERIFIED |
| Camera shake | No scene command. The game has an *arena* shake (`start_arena_shake`, `func_8001B080`, stage-set bones; `lifted.cpp:10272-10273`, `10934-10935`), used in matches. | NOT SUPPORTED in scenes |
| Fade to black between shots | Effect 0 or a place transition (EFFECTS_REFERENCE) | SOURCE VERIFIED |

## 7. Free camera (F6)

* Ultimate No Mercy ships the AkiMods free camera: F6 takes the camera; mouse looks; W A S D, wheel, Space and
  Ctrl move; Shift is faster; F6 gives it back (`mod/README.txt:331-333`; `libs/AkiMods/mods/camera/README.md`).
  **[DOCUMENTED]**
* It hooks the game's view-projection multiply (`CAMERA_FUNC` = `func_80001580`, matrix `0x80062BA8`) and rebuilds
  the matrix from its own eye and angles (`libs/AkiMods/mods/camera/src/camera.c:254-259`). That function is used
  for every 3D frame, so it should apply to scenes too. **[SOURCE VERIFIED] (hook point)**
* **Caution:** the original developer replaced the view matrix by the same kind of look-at override
  (`qa_camera_mul`, `mod/src/announce.c:889-896`) in a story scene and got "a black picture, the bubble lost"
  (`mod/NOTES.md:2315`). That is why `story_cam_cut` was written. Whether the F6 camera shows the same problem in
  scenes is **[REQUIRES IN-GAME TEST]** (TEST_PLAN T-CAM-04).
* The game culls with its own camera, so a far-away free camera shows missing pieces
  (`libs/AkiMods/mods/camera/README.md`, "Limits"). **[DOCUMENTED]**
* Free camera is a **live** tool. It cannot be scripted from a story. **[NOT SUPPORTED]** as a scene command.

## 8. Custom camera coordinates

**Already implemented, not exposed.** `story_cam_cut(ex, ey, ez, lx, ly, lz)` (`mod/src/story.c:748-769`) writes
the scene camera's position (`0x80104478`), angles (`0x80104484`: pitch = atan2(−dy, horizontal), heading =
atan2(dx, dz), roll 0), eye (`0x80104490`), look point (`0x8010449C`), the path values (`0x80104540`), clears the path
directions (`0x80104528`), resets the shot memory (`0x800F5594 = -1`), marks the shot taken with no actors
(`0x80133C68 = 0x100`) and clears the focus (`0x80106138 = 0`). Bubbles draw as normal. **[SOURCE VERIFIED]**

In production it is used by:

* `SO_CAM`: JR and King, eye = table + (0, 110, 330), look = table + (0, 104, 0) (`story.c:781-786`).
* `SO_TRON`: the arena screen, eye = (0.75·x, y − 0.15·d, z − d) looking at the screen centre
  (`story.c:794-806`).

Both are **[DOCUMENTED]** as working in QA (`STORY_UPGRADE_REPORT.md`; `qa/scenarios/story_tron_arenas.json`,
`006_tron_table.json`).

> **Update (2026-12-15):** the plan below (a new scene op plus a JSON key) needs a program build, so it cannot be
> delivered from this repository. The current route is a separate add-on mod that does the same writes. Commands
> travel as JSON `raw` steps, and the add-on can also move the camera between framings frame by frame
> (RESEARCH_REPORT §7.1, §7.3 priorities 3–4).

**What a custom-camera feature needs (earlier plan, not done):**

1. A new scene-op kind (for example `SO_CAMXYZ`) carrying six coordinates in the pack's scene-op extension (today
   8 bytes: kind, count, first, arg; `storyc.py:638`). This changes the **mod and compilers**, not the original
   engine.
2. A JSON step, for example `{ "camera": { "eye": [x, y, z], "look": [x, y, z] } }`.
3. A coordinate survey of each set (TEST_PLAN T-CAM-02), because the repository holds no set coordinates.

Feasibility: **high**. The writing code exists and is proven in two places. The camera cannot glide between two
custom positions without more code (it is a cut), and story_cam_cut uses a fixed 500-unit look distance.

## 9. Open questions

| # | Question | How to settle | Tag |
|---|---|---|---|
| C1 | Full list of moves in `0x80124148` (from/to pages, point counts) | Rig dump (T-CAM-01) | **SNAPSHOT 1**: 231 moves, 82 from page `0x37` |
| C2 | Which shots glide, which cut | Dump + view (T-CAM-01) | **SNAPSHOT 1**: motion and frame count per shot (SNAPSHOT_1_FINDINGS §4) |
| C3 | Coordinates of each set's marks and shots | Rig dump of marks and paths (T-CAM-02) | UNKNOWN |
| C4 | Does F6 work in scenes (the black-picture risk) | T-CAM-04 | REQUIRES IN-GAME TEST |
| C5 | Does a masked shot drift for 256 frames after a cut | T-CAM-03 | REQUIRES IN-GAME TEST |

# Engine Limitations

Every limit that applies to Story Mode cutscenes in Ultimate No Mercy 0.87.0, where it comes from, and whether
it is the original engine's or one the mod chose. Tags: see [README.md](README.md#classification-legend).

"Engine" = the original game's code (decompiled in `lifted.cpp`). "Mod" = `mod/src`. "Compiler" =
`mod/gen/storyc.py` and its C++ twin `arcade_stories.cpp`. A mod or compiler limit can be raised without touching
the original engine; an engine limit cannot.

> **Update (2026-12-15).** Two points from RESEARCH_REPORT §7.1 and §7.3 change how this table reads:
> * **Mod and compiler limits cannot be raised from this repository.** The program, which holds both compilers, and
>   the main mod cannot be rebuilt here. New behaviour goes in a separate add-on mod.
> * **Three "hard" limits are now feasibility questions:**
>   * 4 actors: the shipped game runs the six-man engine;
>   * no new animation data: the program already loads folder animations that are not in the game;
>   * stage IDs: re-dressed sets need no new IDs.

## 1. Scene length and command count

| Limit | Value | Owner | Source | Tag |
|---|---|---|---|---|
| Script region in ovl_b | `0x80125CF8`–`0x8012E038` = 33,600 bytes = **8,400 commands** for all scenes of a story | Engine | `lifted.cpp:12091-12093` (`scene_script_commands`, `scene_path_pointers`) | SOURCE VERIFIED |
| Commands a custom story may install | **2,048** (8,192 bytes, `STORY_SAVE_B`); a larger pack is refused at start | Mod | `mod/src/story.c:29`, `287`, `475` | SOURCE VERIFIED |
| Scene start position | u16 command index in the scene table | Engine | `storyc.py:715`, `736` (`>HHBB`) | SOURCE VERIFIED |
| One `if` block | 255 commands per branch (byte 1 of `0x7F`) | Engine | `storyc.py:428`; `lifted.cpp:135027-135031` | SOURCE VERIFIED |
| Wait per command | 1–254 frames, or 0xFF (until done / A); about 4.2 s at 60 frames a second | Engine | RAW §1; `storyc.py:534-538`; README `mod/stories/README.md:255` | SOURCE VERIFIED |
| Total scene duration | **No limit found.** Waits chain without a cap; nothing counts total frames. | — | `run_scene_commands`, `wait_scene_command` | SOURCE VERIFIED |
| Scenes per story | 6-byte scene records; nodes + parts + scenes + 28 bytes ≤ **8,192** (`STORY_SAVE_A`) | Mod | `story.c:28`, `287-299`, `475` | SOURCE VERIFIED |
| Pack file size | 1 MiB (`rt_pack`) | Mod | `story.c:600` | SOURCE VERIFIED |
| Stories in the list | 4,096 (`RT_MAX`) | Mod | `story.c:595-603` | SOURCE VERIFIED |
| Scene ops (tests / sets / Titantron / camera) per story | < 4,096 (`0xF000 \| k`, k 12 bits) | Mod | `storyc.py:637` | SOURCE VERIFIED |

## 2. Characters

| Limit | Value | Owner | Source | Tag |
|---|---|---|---|---|
| On screen at once | 4 | Engine | INTERACTION_REFERENCE §1 | SOURCE VERIFIED |
| Different Superstars per scene | 4 | Engine (compiler enforces) | `storyc.py:255` | SOURCE VERIFIED |
| Named in a scene's text | 8 | Engine | `lifted.cpp:88069-88075`; `storyc.py:714`, `730` | SOURCE VERIFIED |
| Cast roles in a story | 4 (3 with a title match) | Engine (8 role places) | `storyc.py:553-561` | SOURCE VERIFIED |
| Superstars per cast role (recast list) | 8 | Compiler | `storyc.py:567` | SOURCE VERIFIED |
| Teams in a match | 2 men at most per team | Engine | `mod/stories/README.md:168`, `320` | DOCUMENTED |

## 3. Dialogue and text

| Limit | Value | Owner | Source | Tag |
|---|---|---|---|---|
| Characters per line | 48 (a `{name}` counts 10) | Compiler, from "what fits" in QA | `storyc.py:114`; `mod/NOTES.md:2316` | SOURCE VERIFIED (limit) / DOCUMENTED (why) |
| Lines per speech bubble | 3 | Compiler | `storyc.py:115` | SOURCE VERIFIED |
| Lines per narration page | 7 | Compiler | `storyc.py:115` | SOURCE VERIFIED |
| Lines per requirement text | 3 | Compiler | `storyc.py:115` | SOURCE VERIFIED |
| Question + options | 5 lines; 2–4 options; 28 characters an option | Compiler / Engine (`0x4N`, N ≤ 15) | `storyc.py:114-115`, `385-398` | SOURCE VERIFIED |
| Strings per story | 512 (`STORY_TEXT_N`) | Mod | `story.c:26` | SOURCE VERIFIED |
| Text buffer per story | 16,384 bytes (`STORY_BUF`) | Mod | `story.c:27` | SOURCE VERIFIED |
| Text IDs | `0xE000` + n | Mod | `story.c:19`; `storyc.py:18` | SOURCE VERIFIED |
| Variables | 32 | Mod | `story.c:135`; `storyc.py:104` | SOURCE VERIFIED |
| Condition depth | 16; 255 bytes a condition | Mod | `storyc.py:96`, `820` | SOURCE VERIFIED |
| Chapters | 11 | Engine (chapter table) | `storyc.py:1009` | SOURCE VERIFIED |
| Menu name | 24 letters | Compiler | `storyc.py:1064` | SOURCE VERIFIED |
| Mid-match triggers | 16 a match | Compiler | `storyc.py:892` | SOURCE VERIFIED |

## 4. Animation, camera and place

| Limit | Value | Owner | Source | Tag |
|---|---|---|---|---|
| Scene animations | 61 (0–60) | Engine (ROM table) | `lifted.cpp:12076-12079`; `storyc.py:530-533` | SOURCE VERIFIED |
| Marks | 99 (0–98); walk start 0–97 | Engine (ROM table) | `lifted.cpp:12087`; `storyc.py:283-285`, `443` | SOURCE VERIFIED |
| Camera shots | Whatever the move table at `0x80124148` holds (44 known) | Engine (ROM table) | CAMERA_REFERENCE §3 | SOURCE VERIFIED / UNKNOWN (full list) |
| Camera from shot to shot | Every move starts from page `0x37`; no A → B glides | Engine | `lifted.cpp:136398` | SOURCE VERIFIED |
| Places | 0–15 by command; 1–8 by JSON | Engine / Compiler | LOCATION_REFERENCE §2–3 | SOURCE VERIFIED |
| Stage IDs | < 25 real; ≥ 25 nothing | Engine | `lifted.cpp:136521-136527`; `hooks_recomp.c:95-114` | SOURCE VERIFIED |
| Scene index table | 28 entries (`0x80125870`) | Engine | `lifted.cpp:12075` | SOURCE VERIFIED |
| Effects | 0–15 (11–15 do nothing); JSON 0–10 | Engine / Compiler | EFFECTS_REFERENCE §1 | SOURCE VERIFIED |
| Opcodes | 10 kinds (§ RAW_COMMAND_REFERENCE) | Engine | `lifted.cpp:134881-135160` | SOURCE VERIFIED |

## 5. Are matches mandatory?

| Level | Answer | Source | Tag |
|---|---|---|---|
| Story JSON | **Yes.** Every node must have a `match`: "node %r has no match" | `storyc.py:1058` | SOURCE VERIFIED |
| Story node format | A node carries a match type, rule preset and slots (18 bytes: +C title, +D match type, +E rule preset) | `mod/STORY_NOTES.md` (node layout); `story.c` | SOURCE VERIFIED |
| Engine scene playback | **No.** The scene sequencer `play_scene_script` (`0x29`–`0x2E`) runs a script from any position. Sequence `0x2D` plays a **victory scene after an ordinary match outside Story Mode** (`pick_victory_scene`, `lifted.cpp:134246-134253`). | `lifted.cpp:138392-138397` | SOURCE VERIFIED |
| Story Mode flow without the match | Whether a story node can be advanced without playing its match is not established | — | UNKNOWN |

See [DIRECTOR_MODE_FEASIBILITY.md](DIRECTOR_MODE_FEASIBILITY.md) for the consequences.

## 6. Other constraints

| Constraint | Detail | Source | Tag |
|---|---|---|---|
| No new assets, no 2D overlays | The original developer's hard rules for the story upgrade (it was not a technical limit) | `STORY_UPGRADE_TASK.md:21-25` | DOCUMENTED |
| Text box positions | Fixed by box kind (top bubble, narration, bottom) | `lifted.cpp:134957-134962` | SOURCE VERIFIED |
| Fonts | The game's text maker; the story list shows a name the text maker cannot make as blank | `mod/NOTES.md:2318-2319` | DOCUMENTED |
| One unexplained freeze | 2026-11-01 23:22, in a speech bubble (renderer lock), not reproduced | `STORY_UPGRADE_REPORT.md:12-13`, `137` | DOCUMENTED |
| Skipping | After A with a skippable wait, the rest of the scene runs without waiting | `lifted.cpp:137352-137354`, `135162` | SOURCE VERIFIED |
| Overlay residency | Tables live in ovl_a (nodes, parts, scenes, starts) and ovl_b (scripts, anims, marks). story.c installs only when its overlay is loaded and restores the game's copy when the story stops. | `story.c:281-283`, `346-362`, `411-420` | SOURCE VERIFIED |
| Taunt redirection side effect | While a custom story runs, scene animations 18–21 and 24 are not the game's originals | `story.c:306-309`, `358-360` | SOURCE VERIFIED |
| Platform | Windows x64 build (`build_exe.ps1`); research and tests in this phase ran no build | repository root | SOURCE VERIFIED |

## 7. Summary: what is hard vs soft

* **Hard (engine):** 4 actors; 61 animations; 99 marks; the shot table; places by scene index and stage < 25;
  no contact physics; no light colour; no camera shake; no arbitrary music.
* **Soft (mod / compiler, can be raised or exposed without touching the engine):** 2,048 commands; text sizes;
  timed bubbles; raw-only features (waypoint walks, locked shots, places 9–15, effects 5/6/9/10 by name);
  belts in scenes; held objects; custom camera coordinates (story_cam_cut); "every node has a match".

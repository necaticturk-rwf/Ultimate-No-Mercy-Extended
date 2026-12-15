# External Open-Source Research — Story Mode Expansion

**Date:** 2026-12-15 · **Scope:** community AKI projects checked for reusable source, formats, hooks and techniques for
NMU's priorities (RESEARCH_REPORT §7.3). Research only: nothing was built, installed or changed in the game.

**Tags.** The usual tags (README) plus four for how a finding relates to Ultimate No Mercy 0.87.0 ("UNM"):

* **DIRECT**: usable as is.
* **TECHNIQUE**: a proven method to re-implement in our add-on.
* **FEASIBILITY**: evidence that something can work.
* **SPECULATION**: not shown.

## 1. What was checked

| Source | Revision read | Licence | Already in UNM? |
|---|---|---|---|
| [jessetbh/AkiMods](https://github.com/jessetbh/AkiMods) | `654add5` (2026-11-24) | GPL-3.0 (compatible with UNM) | **Partly.** UNM bundles an older copy (`libs/AkiMods`: camera, cheats, quickmatch). Upstream adds `mods/modelimport`, conversion tools and `examples/starter-nomercy`. The camera mod is identical |
| [jessetbh/WWFNoMercyRecomp](https://github.com/jessetbh/WWFNoMercyRecomp) | `4ef01c5` (2026-11-24) | GPL-3.0 | UNM's program is a fork of it. Upstream has natives UNM lacks (`aki_models_read`, `aki_models_list`, `aki_log`; `src/main/main.cpp:829-1031`) |
| [and0p/aki_n64_decomp](https://github.com/and0p/aki_n64_decomp) | `c972b96` (2026-12-14) | MIT | No. Covers the **match** overlay (No Mercy `ovl_e`): "the story modes are not in scope" (README) |
| [AKI-Club/VPWStudio](https://github.com/AKI-Club/VPWStudio) | `a6452ff` | MIT | Its appearance-format notes are already used (`mod/gen/mkparts.py:196`) |
| [AKI-Club/vpw2](https://github.com/AKI-Club/vpw2) | `bc8d579` | none stated (read only) | No |
| [AKI-Club/docs](https://github.com/AKI-Club/docs) (wiki) | `e98060a` | none stated | No. The No Mercy page is 12 lines |
| [dotGrx/AKI-Model-Blender-IO-Addon](https://github.com/dotGrx/AKI-Model-Blender-IO-Addon) | `f05b54d` (2021) | none stated (read only) | No |
| [PlatynumX/AKISoundStudio](https://github.com/PlatynumX/AKISoundStudio) | `5dd0b49` | Unlicense (public domain) | No (UNM has its own VADPCM encoder, `src/romimport/ri_vadpcm.cpp`) |
| [martymonero.com move-format article](https://martymonero.com/blog/aki-n64-wrestling-move-format), [tools](https://martymonero.com/tools) | read 2026-12-15 | article: no licence (facts only). AKI Anvil: browser app, no published source licence | No |
| [VPW Studio manual, appendix C](https://vpw.ajworld.net/vpwstudio/Manual/appendix_c.html) | read 2026-12-15 | — | — |
| Retro Randy Price's AKI Animation Editor; video [7er7rR0PrY4](https://www.youtube.com/watch?v=7er7rR0PrY4) | oEmbed only | — | — |

On the last row:

* The video is "AKI Animation Editor Tutorial" by *Retro Randy Price (RandyManFoo)*. YouTube asks for a sign-in, so the
  content was not seen.
* No public source or download of the editor was found. A web search ties it to the No Mercy Plus hack.
* UNM already imports No Mercy Plus V3 content (`tools/handlers/handlers/customs/nmplus.py`).

Searches found no other public project working on AKI Story Mode scenes. AkiTools (the glTF → AKI converter
`modelimport` needs) is not public; it was not accessed.

## 2. Discoveries, ranked by value to the first milestone (positions, facing, cameras)

### 2.1 The F6 camera mod's camera override — TECHNIQUE, bundled, proven

* **What exists.** `libs/AkiMods/mods/camera/src/camera.c` hooks `CAMERA_FUNC` = `func_80001580` (No Mercy,
  `mod.psd1`). That function builds `CAMERA_MATRIX` (`0x80062BA8`) = view × projection. On return, the mod rebuilds
  the matrix from its own eye and angles (`look_at`, `capture_game_view`, `build_free_view`). It works in every game
  state, because every model is drawn with model × `CAMERA_MATRIX`.
* **Source / licence.** In this repository; GPL-3.0.
* **Applies to 0.87.0.** Yes. `aki_camera.nrm` ships in UNM and loads beside the main mod. The hook point is proven in
  the shipped game.
* **Adaptation.** The add-on gets a second custom-camera path. The first stays `story_cam_cut`, the game's own scene
  camera state (RESEARCH_REPORT §7.3 priority 3). On the second path, a custom shot rebuilds `CAMERA_MATRIX` from
  eye / look-at each frame:
  * any framing, roll, smooth moves and shake, with no dependence on the scene camera's logic;
  * known limit: the game culls by its own camera ("flying far away can show unfinished edges", camera README).
* **Authoring aid inside the game.** UNM's program offers the keyboard and mouse natives the camera mod uses
  (`main.cpp`: `recomp_get_key_down` …). The add-on could therefore read out the F6 camera's eye and look-at, so NMU
  frames a shot in the game and copies the numbers into JSON. How to show the numbers on screen is to be designed.
* **Effect.** Lowers the risk of priorities 3–4: one hook point is already proven in the shipped game. No planned test
  is removed.
* **Smallest proof.** In the milestone-1 test story, one shot set through the matrix path beside one through
  `story_cam_cut`.

### 2.2 No Mercy match decompilation notes — TECHNIQUE + DOCUMENTED facts (`and0p/aki_n64_decomp`, MIT)

| Fact (file) | Use for us |
|---|---|
| A **half turn is 2048** facing units ("behind is the other wrestler's facing + 2048", `games/nomercy/docs/animation_data.md` §Placing a paired move) | Independent confirmation of snapshot 1's 4096-per-turn reading (priority 2). DOCUMENTED |
| **Lock-up spacing 73.5 (front) / 53.5 (rear)**, defender facing = attacker's + 2048 (`docs/grapples.md` §Slide in; `src/nm_grapple.cpp:1343-1344`). In a grapple move, **the receiver's animation is the attacker's + 1** and "where the bodies are each frame comes from the animations themselves" (`animation_data.md`) | **The rule for synchronized moves (priority 8)**: place the receiver 73.5 units in front, facing the attacker, and start file *n* and *n* + 1 in the same frame. Snapshot marks 11 / 12 are 70.7 apart and face each other, so F02 (the stock Stunner pair) is expected to line up. F02 becomes a confirmation, not a discovery |
| Per-state placements, for example 40 from the other wrestler (states 0x3A / 0x3C / 0x40), 100 behind (0x65), corner offsets 73.5 / 91.5 (`animation_data.md` table) | The offsets for other paired moves (priority 8) |
| 36-byte animation record: object spawn kind (+0x0C) and its frame (+0x0D), active and reversal windows, flight frames (`animation_data.md` §The record) | Props that come with a move (priority 11); timing for reactions |
| Match camera: `camera_target` frames the bounding box of the wrestlers in play (centre at half the box, distance from the larger extent). `camera_preset` gives close-ups "behind the slot by its facing", eased by `camera_smooth` (`symbols/bulk.toml:4131-4223`) | **Named framing helpers** for the add-on (priority 3–4): "frame A–D", "two-shot A and B", "over A's shoulder", computed from live positions instead of hand-typed coordinates. Match-overlay code: re-implemented, not called (it is not loaded in scenes) |
| Object records `g_objects` 0x8016AE10, 180 bytes (`objects_and_weapons.md`) | Match overlay only; reference for priority 11 |

* **Applies to 0.87.0.** Facts about the same game (No Mercy USA Rev 1), but match code.
* **Smallest proofs.** Pairs: F02 as already packaged. Framing: one "frame all four" shot in the milestone-1 story.

### 2.3 The AKI animation format, fully described — DOCUMENTED (Marty Monero's article; VPW Studio appendix C)

* **Format.** A 4-byte header (base angle, header kind, duration in half frames), then **98 bytes per frame**:
  * 19 bones × 4 B (three 10-bit angles, unit 360/1024°);
  * 1 root translation;
  * 6 relative translations.
* **Properties.**
  * Bones are **world-space orientations**.
  * The skeleton block is byte-identical in all six games.
  * A 36-byte event record sits in a separate file.
  * The article re-encodes all 27,789 animation files of the six games byte for byte.
* **Shared motions.** VPW2 → No Mercy 91 %, WrestleMania 2000 → No Mercy 92 %, Revenge → No Mercy 77 %.
* **The older notes.** VPW Studio's appendix C gives an older, less exact reading of the same frames (12 / 8 / 12-bit
  "pivot / rotation"). The article's version is checked by emulation, so ours follows it.
* **Unused complete moves.** No Mercy holds complete moves no wrestler uses. Example: the Shooting Star Press,
  animation **0x40D5** (master move 0x30D4, damage index 1635). Its file number is inside the range a scene animation
  entry plays as an absolute file (0x2DD9–0x4C02, `actor_animation_file`, `lifted.cpp:74328`). So it is a scene
  animation available today, with no import.
* **Licence.** Facts and formats (not copyrightable as such); no code copied. AKI Anvil exports ROM patches (`.bps`).
  These **cannot be used with UNM**, whose first start accepts only the clean ROM (`arcade_firstrun.cpp:20-24`).
  Anvil can still serve as a local catalogue: it names 2,136 No Mercy moves, so NMU can look up an animation's file
  number by name.
* **Effect.** Priority 10 (new animation data) is a known, simple format, not a research unknown. Making new motion
  still needs an authoring step (an editor, or a converter from Blender); that choice is NMU's.

### 2.4 UNM already imports animations from other AKI games — FEASIBILITY (internal, found during this research)

Not external, but it changes priorities 9–10 more than any external project.

* **Built-in move libraries** made from the player's own ROMs: all of Revenge's moves (`movelib_revenge.bin`), and the
  WrestleMania 2000 moves No Mercy lacks (`arcade_wrestlers.cpp:166-176`).
* **A wrestler folder's own moves** with their own animation files (`moves\movex.json`, No Mercy's form;
  `arcade_wrestlers.cpp:179-197`).
* Both get game file numbers from a pool while a match plays them (`recomp_arcade_move_own`, `:2585`). The main mod
  streams them (`anim_stream`, `recomp_arcade_anim_read`).
* **For scenes.** An add-on can call the same native (any mod may import `"*"` natives) and write the number into a
  spare scene animation entry (priority 7 mechanism).
* **Open point.** `actor_animation_file` plays only 0x2DD9–0x4C02 as files and turns anything else into 0x2DDE.
  Pool numbers come from free numbers below 0x8000 (`arcade_wrestlers.cpp:605-638`). Numbers above 0x4C02 would need
  a hook on `actor_animation_file` (`0x800E609C`) to pass them through. REQUIRES IN-GAME TEST.
* **Smallest proof.** One actor plays a Revenge library move in a scene.

### 2.5 `aki_modelimport` (upstream AkiMods, GPL-3.0) — TECHNIQUE only, not compatible

* **What it does.** Draws models converted from glTF / OBJ in place of wrestlers in No Mercy, animated by the game's
  skeleton, by hooking the node emitter `func_800028B4` (`mods/modelimport/src/adapters/nomercy.c`).
* **Why it does not fit 0.87.0:**
  * it imports `aki_models_read` / `aki_log`, which UNM's program does not export;
  * UNM's main mod already replaces `func_800028B4` (`mod/recomp/hooks_recomp.c:74`);
  * it overlaps UNM's own model system (`src/romimport/ri_akimodel.*`);
  * its converter (AkiTools) is not public.
* **Value.** Reference for drawing custom geometry from a mod (priority 5). UNM already does that itself
  (`announce.c`, `tron.c`, arena close-ups). Not for milestone 1.

### 2.6 Smaller finds

| Find | Licence | Use | Tag |
|---|---|---|---|
| AkiModel limits: ≤ 127 vertices and ≤ 127 faces per mesh, 1-byte coordinates with a scale byte, 8-byte vertices (appendix C; VPW Studio C#) | MIT | Art budget for the Commissioner's Office and furniture (priority 5) | DOCUMENTED |
| Blender AKI `.model` import / export add-on (~600 lines Python) | **none stated** | Possible authoring path for furniture. Reuse needs the author's permission; the format is documented anyway | FEASIBILITY |
| No Mercy sound banks: CTL / TBL ROM offsets of banks 00 (music, misc), 01 (game sounds and voices, 165 records) and 02 (entrance themes) (`NO_MERCY_SOUND_TRACE.md`); a 294-row label table, partly named (`data/no_mercy_sounds.csv`) | public domain | Names for scene sound effects (priority 12). Wave numbers are not the game's sound-call numbers; the selector map is in the tool | DOCUMENTED |
| UNM's arena folders: per-arena replacement of the stage set's files (`tools/arena_folder.py`) — added arenas only | in UNM | Precedent for room art; backstage sets still need the redirection route (priority 6) | SOURCE VERIFIED |
| VPW2 decompilation: its cutscene segment is not decompiled (`src/seg1_cutscene` is 9 lines) | none stated | No value beyond UNM's own converted code | — |
| VPW Studio's No Mercy Story Mode editor | MIT | A stub: file IDs in comments, 61 lines (`Editors/NoMercy/StoryMode_NoMercy.cs`) | — |

## 3. Roadmap changes justified by this evidence

Applied to RESEARCH_REPORT §7.3. Milestone 1 (priorities 1–3) keeps its scope.

1. **Priority 2:** facing units confirmed by an independent source (2048 = half turn).
2. **Priorities 3–4:** two camera paths (`story_cam_cut`; the matrix override proven by the F6 mod). Add named framing
   helpers re-implemented from the match camera's rules. An in-game shot read-out using the F6 camera is optional.
3. **Priority 8:** concrete pair rule (receiver = attacker + 1, 73.5 in front, facing back). Unused complete stock
   moves (for example 0x40D5) are playable in scenes now.
4. **Priorities 9–10:** UNM's own move libraries and folder animations do the import. The spike shrinks to one
   question: can a scene play a pool number (hook on `0x800E609C`)? The format is fully documented.
5. **Priorities 5–6:** `modelimport` is not a shortcut. The path stays UNM's own model and arena code.
6. **Priority 12:** AKI Sound Studio's labels for sound naming.

**Tests.** No new test. F02 keeps its place before step 3, now with a known expected result. No other planned test
is removed.

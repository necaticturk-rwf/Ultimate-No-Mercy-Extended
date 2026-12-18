# NMU Cutscene Lab — Phase 1 Research Report

**Subject:** the Story Mode cutscene engine of Ultimate No Mercy 0.87.0 \
**Date:** 2026-12-11 \
**Branch:** `nmu/cutscene-lab-research` (from `e070b87`) \
**Scope:** research only; no game, mod, compiler or tool file was changed \
**In-game testing:** none in this phase (see [TEST_PLAN.md](TEST_PLAN.md))

Tags: see [README.md](README.md#classification-legend).

> **Update after snapshot 1 (2026-12-15):** the data gap described below is largely closed. The first in-game memory
> snapshot gave the animation, camera, mark, stage and victory tables. See [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md).
> In short:
> * **The laugh problem is a misnamed animation.** ID 14 is the match's "dazed after a move" animation on everyone,
>   not a per-character table entry.
> * **All animation IDs except the taunts are the same on every character.**
> * Two stock **two-man pairs** exist: the Stone Cold Stunner (32 + 33) and a strike reversal (31 + 36).
> * There are **37 unused camera moves** and several **useful unused marks** (a walk path along the ropes, a line-up,
>   corners, a likely hiding place).
>
> The statements below on paired animations and facing units are corrected there. The remaining in-game tests are
> in TEST_PLAN §9.

> **Update, delivery and priorities (2026-12-15):** the game program and the main mod cannot be rebuilt from this
> repository, so new JSON keys in the compilers cannot be delivered from here. A **separate add-on mod** can: its build
> needs no ROM, and the repository's own tools reproduced a shipped mod's code byte for byte. New directing commands
> would travel as JSON `raw` steps. Hard limits below (4 actors, no new animation data, stage IDs) are now
> feasibility questions, not final answers. See §7.1 and §7.3.

---

## 1. Executive summary

Ultimate No Mercy's custom story scenes run on **the original WWF No Mercy Story Mode interpreter**, unchanged.
The mod (story.c, the two compilers) writes custom scripts into the game's tables, adds five behaviours through one
hooked condition opcode, and restores everything when the story stops. **[SOURCE VERIFIED]**

The interpreter is small: **ten opcode kinds** of 4-byte commands, an animation table of 61 entries, a mark table
of 99 positions, a camera move table, and a 28-entry place lookup. The decompiled source in this repository is
complete enough to explain every opcode, every wait rule and most data paths. What it does **not** contain is the ROM
data those tables hold (which animation an ID plays, where marks are, what shots look like). That is the main gap,
and it can be closed with RAM snapshots that the QA harness already produces.

The engine can do noticeably more than the JSON format exposes:

| Capability | Engine | JSON today |
|---|---|---|
| Arbitrary camera position and look-at point | yes (`story_cam_cut`, used for Titantron / announce table) | no |
| Locked, non-tracking camera shots | yes (actor mask 0) | no (raw) |
| Wait for a camera glide to finish | yes (`6M FF`) | no (raw) |
| Multi-waypoint walks | yes (two consecutive `0x2A`) | no (raw) |
| Other venues' stage sets as backdrops | yes (place 9–15) | no (raw) |
| Championship belt on a scene actor | yes (cast part +0xA) | no |
| Object in an actor's hands | yes (per-animation flag bits) | only what stock animations carry |
| Auto-closing speech bubbles | yes (`0x30` with a frame count) | no |
| Entrance pyro / light effects 5, 6, 10; song cue 9 | yes | only as `"effect": n` |
| Fade style per cut | yes (transition 0–3) | yes, undocumented (`"fade"`) |
| Any mark 0–98 | yes | yes, undocumented (`"mark"`) |

Hard limits: 4 actors on screen; 61 animations; no paired (grapple) animations (except the two stock pairs found by
snapshot 1); no contact or hit logic; no light
colour, camera shake or arbitrary music; every scene shot starts from the same camera page.

The **laugh / Vince McMahon** issue most likely comes from how animation IDs resolve: values 1–291 are indices
into **each character's own animation table**, so the same ID can play different animations on a non-wrestler.
One test session settles it.

Scenes without matches are realistic as mod-side work, because the engine already plays scene scripts outside
Story Mode (victory scenes). Since the 2026-12-15 clarification this is only an optional Story Mode node, not a
separate Director Mode (§7.0). A **Commissioner's Office** is realistic as a **re-dressed existing
set**, using the table-redirection technique the mod already ships for arena entrance close-ups. A brand-new stage
ID is not realistic.

## 2. Upstream check and version attribution

| Repository | Ref | Commit | Date | Content |
|---|---|---|---|---|
| `shadynightinteractive/ultimate-no-mercy` (upstream) | tag `v0.86.0` | `f419672` | 2026-11-26 | First public source release |
| upstream | `main` | `5663458` | 2026-11-26 | README only |
| upstream | tag `v0.87.0` = `main` = `HEAD` | `7d2809d` | 2026-11-29 | 0.87.0 (Survivor Series, Royal Rumble fixes, …) |
| `necaticturk-rwf/Ultimate-No-Mercy-Extended` (this fork) | `main` | `e070b87` | 2026-12-07 | + `importer-research/` only (18 files, research notes and scripts) |

Checked on 2026-12-11 with `git ls-remote https://github.com/shadynightinteractive/ultimate-no-mercy` and the
GitHub API (`fork: true`, parent `shadynightinteractive/ultimate-no-mercy`). **There is no upstream version newer
than 0.87.0**, so every finding in this research applies to 0.87.0. **[SOURCE VERIFIED]**

### 2.1 What 0.87.0 changed in the story system (vs 0.86.0)

`git diff f419672 7d2809d` on the story-related files:

| File | Change | Affects cutscenes? |
|---|---|---|
| `mod/src/story.c` | +3 lines: Survivor Series card caption; Survivor Series / Royal Rumble count-out hooks | No |
| `exe/.../main/arcade_stories.cpp` | Wrestler-folder voices for the AI prompt | No |
| `mod/stories/README.md`, `AI_STORY_PROMPT.md`, `_voices.json` | AI prompt workflow; Chris Benoit's voice; the player's own wrestlers | No |
| `mod/src/media.c`, `mod/src/tron.c` | Folder themes and videos at entrances ("bigshow" fix) | Indirectly: entrances inside scenes |
| `mod/recomp/hooks_recomp.c` | Survivor Series team-match hooks | No |

The scene interpreter, the compilers' scene tables, the pack format and story.c's scene ops are **identical** in
0.86.0 and 0.87.0. **[SOURCE VERIFIED]**

### 2.2 Fork-only content

`importer-research/` (commit `e070b87`) covers a ROM importer (Saturday Night, legacy Freem tools). It does not touch
scenes, but its notes on AKI model formats are relevant to custom environment art (CUSTOM_ENVIRONMENTS §5).

## 3. Architecture

```
story JSON ──storyc.py / arcade_stories.cpp (byte-identical compilers)──▶ story pack ('NMSP', v1, 64-byte header)
   │                                                                     (mod/src/story.c:116, 146)
   ▼ story_start → story_install (mod/src/story.c:346-362, 472)
ovl_a tables: nodes 0x800F8FA4, parts 0x800FBE68, scenes 0x80102030, chapter starts 0x800F8E90
ovl_b tables: scripts 0x80125CF8, (+ animation entries 18–21, 24 redirected to taunts)
   │  (the game's own copies saved; restored by story_stop, story.c:411-420)
   ▼
Story Mode node flow (run_story_node → fill_cast_names: 8 names, 4 men, belts)
   ▼
play_scene_script (N64 0x8010E648), sequences 0x29 setup / 0x2A run / 0x2B entrance / 0x2C title card /
                   0x2D victory scene / 0x2E end             (lifted.cpp:138392-138700)
   ├─ run_scene_commands (0x8010D29C): executes commands until one waits   (lifted.cpp:134800-135178)
   │     └─ 0x7F → scene_condition (0x8010D1E0) ── PATCHED ──▶ story_scene_cond (story.c:771): SO_COND, SO_SET,
   │                                                            SO_STORE, SO_TRON, SO_CAM
   ├─ wait_scene_command (0x8010DF98): per-frame wait, A, questions, effects  (lifted.cpp:137096-137360)
   ├─ update_scene_view (0x8010DE5C): light ease, cast, set build, camera framing, text (lifted.cpp:136794)
   │     ├─ show_scene_cast → update_story_scene_actor: models, animation, belt, held object
   │     └─ frame_scene_shot → move_menu_camera (front-end camera, table 0x80124148)
   └─ play_scene_music (0x8010E604)
Other hooks: func_8010CC38 → story_scene_text (texts), func_8010C998 → media_video_select (Titantron video),
func_8010DD38 hook (stage ≥ 25 crash guard), func_800028B4 → native scene draw (Titantron, JR/King drawing)
(mod/recomp/hooks_recomp.c:74-114, 665, 688-694)
```

## 4. Findings by research area

### 4.1 Camera — details in [CAMERA_REFERENCE.md](CAMERA_REFERENCE.md)

| Finding | Tag |
|---|---|
| Camera op `6M WW SSSS`: M = actors to track (4 bits), S = shot ID, WW = wait (0xFF = until the move ends) | SOURCE VERIFIED |
| Scene shots are front-end camera moves from page `0x37` to S in the scene overlay's table (`0x80124148`) | SOURCE VERIFIED |
| 44 shot IDs known (57–120, by place), plus `0x89` (title card) | DOCUMENTED |
| A move with a short path cuts; a longer one glides on splines; an absent ID does nothing | SOURCE VERIFIED |
| Tracking: average look point of the masked actors, + per-animation height; mask 0 = locked shot | SOURCE VERIFIED |
| No A → B glides; no speed, zoom or FOV control; no camera shake | NOT SUPPORTED |
| F6 free camera exists (AkiMods); in scenes it may hit the same "black picture" problem a similar override did | DOCUMENTED / REQUIRES IN-GAME TEST |
| **Custom coordinates already work** (`story_cam_cut`, story.c:748) but are not exposed to JSON | SOURCE VERIFIED |

### 4.2 Animation — details in [ANIMATION_REFERENCE.md](ANIMATION_REFERENCE.md)

| Finding | Tag |
|---|---|
| 61 scene animation IDs (0–60) from a ROM table of `{u16 value, u16 flags}` | SOURCE VERIFIED |
| Values 1–291 index **the character's own** animation table; `0x2DD9`–`0x4C02` are shared files | SOURCE VERIFIED |
| 30 IDs have names (from the developer's rig notes, which are not in the repository) | DOCUMENTED |
| 31 IDs have no name or description | UNKNOWN |
| Taunts: entries 18–21 and 24 are overwritten during custom stories with own-table entries 227–230 and 235 | SOURCE VERIFIED |
| Flags: entrance (`0x700`), walk (`0x800`), camera height (bits 12–13), look point (bit 15), **held object (bits 0–4)** | SOURCE VERIFIED |
| `laugh` → collapse on Vince McMahon: most likely a relative value (H1); test T-ANI-03 | REQUIRES IN-GAME TEST |
| Grapples / finishers with a victim: no paired animation in scenes | NOT SUPPORTED |
| Facing comes only from marks; no turn command; walks only to the next marks | SOURCE VERIFIED |

### 4.3 Locations — details in [LOCATION_REFERENCE.md](LOCATION_REFERENCE.md)

| Finding | Tag |
|---|---|
| Seven JSON places + black: hall (set 20), locker room (24), boiler room (23), pool hall (21), parking lot (22), the arena's stage, its ring (+ ring without table) | SOURCE VERIFIED (indices) / DOCUMENTED (set numbers) |
| Raw places 9–15 load venues 3–9's stage sets | SOURCE VERIFIED / REQUIRES IN-GAME TEST |
| 99 marks (s16 x, y, z, u16 facing); 56 attributed to places by the compiler; 43 unknown | SOURCE VERIFIED / UNKNOWN |
| Doors: hall 55, 57; parking lot 70, 72, 74 | DOCUMENTED |
| Backstage sets use the same per-index geometry tables the mod already redirects for arena close-ups | SOURCE VERIFIED |
| New stage IDs ≥ 25 are blocked in several places | NOT SUPPORTED |

### 4.4 Character interactions — details in [INTERACTION_REFERENCE.md](INTERACTION_REFERENCE.md)

| Finding | Tag |
|---|---|
| 4 actors on screen, 8 names, 4 story roles | SOURCE VERIFIED |
| No "remove one actor" command; PLACE clears all; workarounds exist | SOURCE VERIFIED |
| Synchronization is by command timing (wait 0 = same frame); no contact logic | SOURCE VERIFIED |
| **Belts in scenes**: engine path complete; compilers always write 0 | SOURCE VERIFIED |
| **Held objects**: tied to each animation's flags; a mod redirect could give any object kind | SOURCE VERIFIED |
| Grapples, finishers, weapon hits, referee | NOT SUPPORTED / DOCUMENTED |

### 4.5 Visual and audio effects — details in [EFFECTS_REFERENCE.md](EFFECTS_REFERENCE.md)

| Finding | Tag |
|---|---|
| Effects 0–15: fade + sound, two sounds, crowd cue (the compiler's `wait`), Titantron video, three entrance-effect cues, music on/off, a delayed song, five no-ops | SOURCE VERIFIED |
| An effect keeps running during later commands' waits in the same batch | SOURCE VERIFIED |
| Place transitions 0–3 (`"fade"`) | SOURCE VERIFIED / REQUIRES IN-GAME TEST (look) |
| Lighting always eases to neutral grey; no colour, no lights out | SOURCE VERIFIED / NOT SUPPORTED |
| Music: songs 7, `0x37`, `0x3E` or off; no arbitrary music; folder themes at entrances | SOURCE VERIFIED |
| Dialogue-free cinematics: possible now; timed bubbles need a compiler option | SOURCE VERIFIED |

### 4.6 Low-level commands — details in [RAW_COMMAND_REFERENCE.md](RAW_COMMAND_REFERENCE.md)

| Finding | Tag |
|---|---|
| Complete opcode list: `0x00`, `0x1P`, `0x2A`, `0x3K`, `0x4N`, `0x5E`, `0x6M`, `0x7F`, `0x80`, `0x9X`, `0xA0`; `0xB0`–`0xF0` = end | SOURCE VERIFIED |
| `0x80` (participants), `0x9X` (champion), `0xA0` (money) are never emitted by the compilers | SOURCE VERIFIED |
| Dangerous: actor nibble > 3, animation > 60, mark > 98, arbitrary `0x7F` skips | SOURCE VERIFIED |
| No opcode was brute-forced; the dispatch has no other cases | SOURCE VERIFIED |

### 4.7 Limitations — details in [ENGINE_LIMITATIONS.md](ENGINE_LIMITATIONS.md)

| Finding | Tag |
|---|---|
| 2,048 commands per story (mod); 8,400 in the engine's region | SOURCE VERIFIED |
| No total scene length limit; 254 frames (or "until done") per command | SOURCE VERIFIED |
| 512 strings, 48 × 3 per bubble, 7 lines per page, 2–4 options | SOURCE VERIFIED |
| Matches mandatory in the story format, **not** in the scene engine | SOURCE VERIFIED |

## 5. Undiscovered potential

Ranked by value for NMU and by how little work they need. "Work" says what must change; none of these touches the
original engine.

| # | Opportunity | Work | Evidence |
|---|---|---|---|
| 1 | Custom camera coordinates per shot | New scene op + compiler | `story_cam_cut` proven in production |
| 2 | Locked shots and glide-and-wait | Compiler options | Engine paths read in full |
| 3 | Timed (auto-advancing) bubbles for broadcast pacing | Compiler option | `0x30` frame-count close |
| 4 | Belts on characters in segments | Compiler option (cast part +0xA) | Full engine chain read |
| 5 | Held objects (microphone, chair, …) on demand | Mod redirect of free animation entries | Taunt redirect precedent |
| 6 | Waypoint walks (enter, cross, exit) | Compiler option | Interpreter look-ahead |
| 7 | Other arenas' stages as backdrops | Compiler alias for places 9–15 | Interpreter indexing |
| 8 | Silent holds (no crowd cue) | Compiler option | Effect 3 behaviour |
| 9 | The 31 unnamed animations | Catalogue (test) | ROM table |
| 10 | Re-dressed sets (Commissioner's Office) | Mod + art | `arena_close` precedent |
| 11 | Scenes without matches (as a Story Mode node; a separate Director Mode is out of scope, §7.0) | Mod front-end flow | Victory-scene path |

## 6. Risks

| Risk | Impact | Mitigation |
|---|---|---|
| Relative animations behave differently per character | Wrong poses on managers and authority figures | Catalogue per character type (T-ANI-02); a per-character "safe set" in the tools |
| Table contents unknown (ROM data) | Guesswork in tools | Snapshot dumps first (TEST_PLAN §1) |
| Overwriting ovl_b tables (marks, animation entries) | Other scenes break if not restored | Follow story.c's save / restore pattern |
| Upstream updates | Merge conflicts in story.c / compilers | Keep NMU changes in new files and small hooks; track upstream tags |
| The unexplained bubble freeze (2026-11-01) | A lost recording | Record crash reports; keep segments short |
| Asset licensing | Cannot redistribute game assets | NMU-original art only |

## 7. Prioritized development roadmap

*Revised 2026-12-15 (second revision): NMU's priority order for scene directing, and how new features can reach the
game.*

### 7.0 Objective and ground rules

**Objective (NMU, 2026-12-15).** Give the existing **Story Mode JSON system** more directing freedom inside the game.
For example: four wrestlers talking in the ring, with full control over where each one stands, which way each one
faces, how each one moves and how the camera frames them. There will be **no** standalone studio, generator, editor
or separate application. Stories stay hand-written JSON, played in Story Mode as today.

**Ground rules:**

1. **Backward compatible.** Every existing story plays exactly as today. A story that uses no new feature is not
   affected in any way.
2. **The decompiled game (`lifted.cpp`) is never edited**, and neither are the main mod's built files.
3. **Every runtime change is undone when the scene ends**, as the main mod does with its animation-table patch
   (`story.c:302-309`, `358-360`, `416`).
4. **Small increments.** Each step ships with one short test story, checked in the game before the next step.
5. **No feature is ruled out without a feasibility check** (NMU, 2026-12-15).

### 7.1 How new features reach the game (finding, 2026-12-15)

**The game program and the main mod cannot be rebuilt from this repository.** `PUBLISHING.md` ("Building from a fresh
clone"): "A clone of this repository does NOT build alone yet". [SOURCE VERIFIED]

* The program needs files made from the ROM (`RecompiledFuncs`, `rsp/nomercy_audio.cpp`).
* The main mod (`nomercy_arcade.nrm`) needs the six-man ROM (`build_mod.ps1:34-37`) and game-data headers made from
  extracted files (`mod/src/*_files.h`).

The earlier plan (new JSON keys in both compilers, new scene ops in `story.c`) is therefore **not deliverable from
this fork**. Both story compilers are inside the program: the game compiles story JSON when it starts.

**A separate add-on mod can be built and delivered.**

| Step | Evidence | Tag |
|---|---|---|
| The game loads extra mods from its `mods` folder. A newly found mod is switched on by itself; one the player added is left as `mods.json` has it | `main.cpp:920-930`, `958-962` (comments on librecomp) | SOURCE VERIFIED |
| A mod the program has no ahead-of-time copy of is translated when it loads | `CMakeLists.txt:566-568` | SOURCE VERIFIED |
| Building a mod needs no ROM and no game build: only the symbol file `exe/WWFNoMercyRecomp/syms/dump.toml` (tracked) | `libs/AkiMods/README.md` ("Building") | DOCUMENTED |
| **Probe, 2026-12-15, in the cloud:** the repository's own `RecompModTool` (`exe/WWFNoMercyRecomp/lib/N64ModernRuntime/N64Recomp`) and zig 0.14.0 rebuilt the shipped F6 camera mod from source. Its code files (`mod_binary.bin`, `mod_syms.bin`) are **byte-identical** to the shipped `exe/WWFNoMercyRecomp/assets/mods/aki_camera.nrm`; only the manifest text (`mod.json`) differs | build run in scratch; nothing committed | SOURCE VERIFIED (build). Loading a **new** add-on: REQUIRES IN-GAME TEST |

**How the add-on works (design, not yet written):**

* **Data path.** New directing commands are written in the story JSON as `raw` steps. Both 0.87.0 compilers accept
  any 8 hex digits (`storyc.py:476-479`, `arcade_stories.cpp:1034-1040`). The add-on reads them from the scene script
  (`0x80125CF8`) while the scene runs. [SOURCE VERIFIED path; format to be designed]
* **Fallback.** Each new command is placed just before an ordinary step (a mark, a shot). Without the add-on, the game
  plays that ordinary step. The exact word format is chosen when the add-on is written, with a static check that the
  words do nothing in the game and in the main mod.
* **Hook points.** All three are game functions the main mod does not replace (it replaces `func_8010D1E0`,
  `hooks_recomp.c:694`):
  * `run_scene_commands` (`0x8010D29C`);
  * `put_scene_slot_on_mark` (`0x8010CE9C`);
  * the frame hook `func_800012B0`. The shipped camera, cheats and quick-match mods already share it with the main
    mod.
* **Precedent.** The main mod already hooks scene functions in the same overlay (`func_8010DD38`, `func_8010F0A8`:
  `hooks_recomp.c:105`, `130`).
* **Caveat.** A function hooked by a new mod runs from the loader's own translation instead of the converted C++
  (`tools/lift/hooks.py:19-21`). Speed and the repaired-functions list (`CMakeLists.txt:95-97`; the list is not in the
  public repository) are UNKNOWN until the first in-game test.
* **Readable JSON keys later (optional).** The same words could later get readable keys such as
  `"at": [x, y, z]` in both compilers. That needs a program built by someone with the full build environment
  (upstream). Stories written with `raw` steps would keep working.

### 7.2 Phase 2 status

| Status | Item |
|---|---|
| Done | Snapshot 1: animation, camera, mark, stage, victory and own tables ([SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md)) |
| Done | Laugh / Vince McMahon explained (ID 14 = the "dazed" file on everyone) |
| Changed | The full recorded Follow-up session is **not a prerequisite** for priorities 1–5 (TEST_PLAN §9). The first in-game test is the add-on's own test story |

### 7.3 Roadmap in NMU's priority order

| # | Capability | Mechanism | Evidence | Tag |
|---|---|---|---|---|
| 1 | **Any XYZ position** per character | After the game copies a mark into the character's place slot, the add-on writes the slot's own float x, y, z (`0x8015C850` + 16 × slot). The mark table's **only** reader is `put_scene_slot_on_mark` (`lifted.cpp:134382-134385`). The character reads the slot once, when placed (`lifted.cpp:177548`), so no other character moves | Coordinates and units: snapshot 1 marks | SOURCE VERIFIED mechanism; whether a raised y (apron, steps) holds: REQUIRES IN-GAME TEST |
| 2 | **Independent facing** | The same slot's facing (4096 = one turn). A later turn in place: a walk to the character's own spot with a new facing. The walk code turns him toward the target, then **turns to the target's facing on arrival** (`lifted.cpp:177244`) | | SOURCE VERIFIED; the look of a zero-length walk: REQUIRES IN-GAME TEST |
| 3 | **Custom camera eye and look-at** | The add-on does what `story_cam_cut` does (`story.c:748-769`: memory writes only, used in production for the Titantron and announce-table shots). Look-at a character: his live position from his actor record | CAMERA_REFERENCE §8 | SOURCE VERIFIED |
| 4 | **Fixed cameras and controlled moves** | Fixed: a custom cut with no characters to track (`0x80133C68 = 0x100`). Moves: the add-on moves the camera between two framings over N frames (eased), with a JSON `wait` of N frames. The same per-frame code gives follow, push-in, orbit and shake | | Mechanism SOURCE VERIFIED; smoothness REQUIRES IN-GAME TEST |
| 5 | **Custom walking paths** | Walk targets are place slots too (4–7). `put_scene_slot_on_mark` also sets them for each point of a waypoint walk (called from `wait_scene_command`), so the add-on can override every point. Speeds: 4 units a frame for walks 10, 34 and 40; 12 for run 22 (`lifted.cpp:177244`) | RAW §5 (waypoint walk) | SOURCE VERIFIED |
| 6 | **Custom environments** (first: the Commissioner's Office) | Re-dressed backstage set (CUSTOM_ENVIRONMENTS Option A). Its redirection (`arena_close`) lives in the main mod, which cannot be rebuilt here, so the **delivery route is a spike at this step**: the add-on swapping the set's tables itself, or an upstream contribution. Priorities 1–4 remove Option B's limit: positions and shots are no longer tied to the base set | CUSTOM_ENVIRONMENTS §2-3 | REQUIRES research + IN-GAME TEST |
| 7 | **Belts and props** | Belts: the game's `set_belt_carrier` (`lifted.cpp:134673`), callable from the add-on. Props: flag bits 0–4 of a scene animation entry choose the object in the hands (`lifted.cpp:136486-136489`); the add-on writes a spare entry for the scene and restores it | Taunt-redirect precedent (`story.c:302-309`) | SOURCE VERIFIED mechanism; object kinds UNKNOWN |
| 8 | **More animations, synchronized moves** | (a) Any of the game's own animation files through a spare scene animation entry (`actor_animation_file`, values `0x2DD9`–`0x4C02`, `lifted.cpp:74332`); a move → file catalogue from the move records. (b) Pairs: attacker and receiver files on two characters in the same frame, at positions from priority 1 (F02 checks the stock pair alignment). (c) **New animation data: feasibility promising, not ruled out.** The program already loads animations that are **not in the game** from wrestler folders ("folder animations": `arcade_wrestlers.cpp:2618-2660`, `recomp_arcade_anim_meta` / `_rom` / `_read`; numbers given out from a pool). Present since the first public release (`f419672`), so in 0.87.0 | SNAPSHOT_1 §2; `native_test/tools/export.py`; `importer-research/` | (a)(b) SOURCE VERIFIED mechanism; (c) spike: can a scene entry name a folder-animation number, and how NMU would make the motion |
| 9 | **Audio, lighting, effects** | Music: the program's media functions are open to any mod (`RECOMP_IMPORT("*", …)`, e.g. `recomp_arcade_entrance_media`, `hooks_recomp.c:59`). Lighting: the per-frame `ease_light_colour` target (`lifted.cpp:136794-136806`). More sounds: the game's sound function with other IDs. Shake: priority 4 | EFFECTS_REFERENCE | Spike per item |

**External research (2026-12-15, [EXTERNAL_RESEARCH.md](EXTERNAL_RESEARCH.md)) refines this table:**

* **Priority 2:** a half turn is 2048 facing units (independent confirmation).
* **Priorities 3–4:** a second custom-camera path. The bundled F6 camera mod's override of `CAMERA_MATRIX` (hook
  `func_80001580`) is proven in the shipped game. Named framing helpers come from the match camera's rules.
* **Priority 8:** the pair rule. The receiver plays the attacker's file + 1 and stands 73.5 units in front, facing
  back. Unused complete stock moves (e.g. 0x40D5) are playable in scenes now.
* **Priorities 9–10:** UNM's own move libraries (Revenge, WrestleMania 2000) and folder animations already import
  motion for matches. For scenes the open point is a hook on `actor_animation_file` (`0x800E609C`) for pool numbers
  above 0x4C02. The animation format is fully documented.
* **Priorities 5–6:** upstream `aki_modelimport` is not compatible with 0.87.0.

**Other limits, now feasibility questions rather than "not supported":**

| Limit | What is known | Next step |
|---|---|---|
| More than 4 characters in a scene | The scene interpreter has 4 character slots (0–3; 4–7 are their walk targets). The shipped game runs the **six-man engine**, so 6 wrestlers exist in matches | Spike after priority 5: can the add-on show and place players 5–6 itself |
| New stage IDs (25+) | Engine checks refuse them (CUSTOM_ENVIRONMENTS Option D). With re-dressed sets the number of rooms does not depend on IDs | Only if re-dressing falls short |
| Story compiler features (readable keys) | Need a program build (§7.1) | Upstream contribution, optional |
| A standalone player, editor or Director Mode application | — | **Out of scope** (objective) |

### 7.4 Order of work

1. **Step 1 — add-on skeleton + priorities 1–3** in one build, built and packaged by GitHub Actions (the mod tool
   from the repository's source, zig from PyPI), with a `.bat` that copies it into the game's `mods` folder and one
   test story. Its first in-game test also proves that a new add-on loads beside the main mod.
   **Built (2026-12-16): [directing/README.md](directing/README.md)** (POS, FACE, CAM). In-game (2026-12-17): the add-on
   loads, but M1's hooks never ran — 0.87.0's converted scene code calls functions directly, so a hook runs only at a
   place compiled into `lifted_changed.inc` `lift_hook_places` (SOURCE VERIFIED; log: hooks left to the live
   recompiler). **M1.1** hooks two such places: they ran in the game, but its shots were planned with a wrong lens and
   x axis (CAMERA_REFERENCE §4). **M1.2** fixes both (`NMU-Directing-M1.2.zip`); REQUIRES IN-GAME TEST (TEST_PLAN §9.0).
   Later steps can only hook listed places, or the places the main mod already hooks.
2. **Step 2 — priorities 4 and 5.**
3. **Step 3 — priorities 7 and 8** (catalogue first; the new-animation spike decides 8c).
4. **Step 4 — priority 6**, after the delivery spike; a placeholder office first.
5. **Step 5 — priority 9.**

Every step starts only on NMU's go-ahead.

**Television production requirements (NMU, 2026-12-16): future priority, not in milestone 1.** Each is investigated
when the milestone it belongs to begins:

| Requirement | Belongs with |
|---|---|
| Wrestler-specific entrance music cues during cutscenes; music start and stop independent of steps | Step 5 (audio). Starting point: the main mod's custom-theme player and effects 7 / 8 / 9 (EFFECTS_REFERENCE) |
| Natural ring promo interruptions; character reactions to arrivals | Step 2 (walk paths, timed facing turns) and step 3 (reaction animations) |
| Better stage-to-ring continuity; controlled entrance duration where feasible | Step 2 (paths from the stage marks to the ring) and the entrance code (`start_scene_entrance`) |
| Broadcast-oriented camera framing | Step 2 (camera moves, framing helpers from the match camera: EXTERNAL_RESEARCH §2.2) |
| Clean segment endings | Step 2 / 5: fades and the transition effects (X14 in the Experimental Lab) |

**Milestone 3 (2026-12-17)** took up the entrance and music rows: MUSIC (a wrestler's entrance theme started or faded
out at any step, folder themes included), promo interruptions and arrivals with M2's TURN /
WALK / FOLLOW, and the entrance options and limits in [directing/NMU_DIRECTING_REFERENCE.md](directing/NMU_DIRECTING_REFERENCE.md)
§2.2–2.3. A seamless stage→ramp→ring walk is not feasible now (separate sets, unknown ramp geometry): TV cuts instead.
Tested in the game with good results (2026-12-17). **Milestone 3.1** added the game's crowd reactions at a set time and
level and the levels of the game's song and the crowd loop (CROWD, MIX; reference §2.4); a folder theme file's volume
stays unsupported. Verified in the game (2026-12-17).

**Milestone 4 (2026-12-17)** took up priority 8 and part of 7: any of the game's animation files on a scene wrestler
(ANIM: hold, loop, delay, release), two-man moves with both bodies aligned (MOVE: Stunner, Rock Bottom, clothesline,
suplex), knockdowns, staying down and get-ups without a teleport, and the game's carried belt (BELT); reference §2.5.
Deferred to **M4.1**: a belt in the hand or raised overhead (needs re-parenting), chairs and other objects (a safe
object-kind catalogue first: an unloaded pool can crash), moves whose files are unknown (the Chokeslam). Emotional
reaction animations: a later milestone, on NMU's request. Tested in the game (2026-12-18): the commands worked.

**Milestone 4 Revision (2026-12-18)** added no command. It found how far the existing ones reach for real broadcast
segments: entrances continue from the game's own stage entrance down the flat aisle (y 0) to a cut onto the apron and the
game's climb-in file; the attacker gets up with the game's own follow-up animation (−9) while the receiver stays down;
silent pauses replace the scene wait whose crowd cue (79) is the boo heard in every NMU promo; a crowd catalogue for cues
69–88. Not feasible for now: a walk on the ramp or the stage floor (0.87.0 applies their heights only in matches) and a
corner climb (the game's slide to the post is code, not animation data). Both need measured height and slide data in
the add-on: candidates for a later milestone. Reference §2.3, §2.5, §2.6. Tested in the game (2026-12-18): the
entrance, the aisle and the climb-in worked; −9 showed no get-up.

**Milestone 4 Revision 2 (2026-12-18, add-on 0.5.0)** added no command: the carried belt shows in the game's own
entrance (BELT also writes the story belt byte the entrance reads), the last pose is held through the scene's fade-out,
and ANIM takes the scene's own animations (each wrestler's taunts), play counts with an automatic give-back and a chain.
The game's name tag comes only with its own entrance, so promo interruptions with a name tag use it. The attacker's
get-up uses the game's post-move recovery file (2171). Reference §2.7 holds ready recipes. Not yet seen in the game.

## 8. Evidence gaps

* `data\storyscenes\SCENES.md`, `data\storyscenes\shots\*`, `data\storyup\*`, `data\arenaport\*`: the developer's rig
  evidence, cited throughout the repository, **not published**. Animation names and shot meanings rest on it.
* ROM tables (animations, marks, camera moves, stage lookup, victory scenes, object kinds): not in the repository by
  design (no ROM data is distributed).
* No Windows build or ROM was available to this research; nothing was run.

## 9. Methodology

1. Upstream check (§2) and the 0.86.0 → 0.87.0 diff of every story-related file.
2. Read the compilers (`mod/gen/storyc.py`, `exe/.../main/arcade_stories.cpp`), the runtime (`mod/src/story.c`), the
   hooks (`mod/recomp/hooks_recomp.c`), the related mod code (`arena.c`, `arena_entrance.c`, `media.c`, `tron.c`,
   `announce.c`, `logic.c`), the AkiMods camera, and the documentation (`mod/stories/README.md`, `mod/STORY_NOTES.md`,
   `mod/STORY_DESIGN.md`, `mod/NOTES.md`, `STORY_UPGRADE_*.md`).
3. Read the decompiled original functions in `exe/WWFNoMercyRecomp/src/game/lifted.cpp` (m2c output, random-tested
   against the original per each function's header) for every scene path: interpreter, waits, sequencer, cast,
   camera, set loading, animation resolution, belts and objects.
4. Cross-checked each compiler table against both compilers.
5. Classified each finding; listed every unknown with the test that settles it.

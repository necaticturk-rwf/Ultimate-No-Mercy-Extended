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

A **Director Mode** (scenes without matches) is realistic as mod-side work, because the engine already plays scene
scripts outside Story Mode (victory scenes). A **Commissioner's Office** is realistic as a **re-dressed existing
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
| 11 | Scenes without matches (Director Mode) | Mod front-end flow | Victory-scene path |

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

Each phase ends with its own review. Phase 2 onward changes the mod and the compilers; the original engine code
(`lifted.cpp`, the recompiled game) stays untouched throughout.

### Phase 2 — Verification (no code changes)

| Priority | Item | Deliverable |
|---|---|---|
| P0 | RAM-snapshot dumps: animations, camera moves, marks, stage lookup, victory table (T-ANI-01, T-CAM-01, T-LOC-01, T-VIC-01) | Data tables appended to the references |
| P0 | Laugh / Vince McMahon (T-ANI-03) | Root cause + safe-animation guidance |
| P1 | Animation catalogue per character type (T-ANI-02) | Named IDs for all 61 |
| P1 | Camera survey (T-CAM-02 … 06) | Shot sheet per place with coordinates |
| P2 | Raw feature checks (T-LOC-02, T-WLK-01, T-INT-03, T-FX-01, T-FX-02, T-TXT-01) | Verified tags |

### Phase 3 — "Cutscene Lab" compiler extensions (compiler + small mod changes)

| Priority | Item |
|---|---|
| P0 | `camera`: `"lock": true` (mask 0), `"wait": "glide"` (0xFF) |
| P0 | `say`: `"auto": frames` (timed bubbles) |
| P0 | Cast `"belt"` (cast part +0xA) |
| P1 | `walk` with `"via": [marks]` (waypoint walks) |
| P1 | `"hold": n` silent waits |
| P1 | Place aliases for raw places 9–15 (named by venue) |
| P1 | New scene op `SO_CAMXYZ` + JSON `{ "camera": { "eye": […], "look": […] } }` |
| P2 | Animation names for the catalogued IDs; per-character warnings in the compiler |
| P2 | Lint: refuse actor nibbles > 3, animations > 60, marks > 98 in `raw` |

Keep `storyc.py` and `arcade_stories.cpp` byte-identical (the existing `storycmp.py` check).

### Phase 4 — Props and environments (mod + art)

| Priority | Item |
|---|---|
| P0 | Held objects: redirect free animation entries to chosen object kinds (with restore) |
| P1 | Commissioner's Office prototype: Option A (re-dressed backstage set) with a placeholder room |
| P1 | Office art in the No Mercy low-poly style |
| P2 | Custom marks for the office (Option B) |

### Phase 5 — Director Mode (mod)

| Priority | Item |
|---|---|
| P0 | Director Mode v1: a front-end entry that plays scenes from a pack without a match (Path 3) |
| P1 | Playlist: several scenes in order (a show's segments) |
| P2 | Recording helpers (hide HUD prompts, fixed timing) |
| P3 | In-game editing and preview (Path 4) |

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

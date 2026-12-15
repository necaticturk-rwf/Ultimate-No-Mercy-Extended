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

*Revised 2026-12-15 for the clarified objective and the snapshot 1 results.*

### 7.0 Objective and ground rules

**Objective (clarified by NMU, 2026-12-15).** Expand what the existing **Story Mode JSON system** can do inside the
game. There will be **no** standalone studio, generator, visual editor, timeline editor or separate application.
Stories stay hand-written JSON, played in Story Mode as today.

The target capabilities:

* new environments and backstage locations;
* new animations and imported gameplay animations;
* wrestling moves and synchronized interactions;
* custom camera positions and moves;
* custom character positions and paths;
* belts, props and accessories;
* audio, lighting and visual effects;
* any other feasible scene-engine enhancement.

**Ground rules for every phase:**

1. **Backward compatible.** Existing story JSON keeps working unchanged:
   * New features are new, optional JSON keys.
   * A story that uses none of them compiles to **the same bytes as today**.
   * The regression gate: every story in `mod/stories/` and `qa/stories_test/` through both compilers, byte-compared
     with the previous build.
2. **Where changes go:**
   * The mod: `mod/src`, `mod/recomp`.
   * The two compilers: `mod/gen/storyc.py` and `arcade_stories.cpp`, kept byte-identical.
   * The decompiled game (`lifted.cpp`) is never edited.
3. **Runtime changes follow the mod's own precedents.** Each is restored when the story stops.
   * **New scene-op kinds.** The pack's scene-op table holds 8-byte records, and `story_scene_cond` dispatches them
     (`mod/src/story.c:771`). Today it has SO_COND, SO_SET, SO_STORE, SO_TRON and SO_CAM (`storyc.py:118`). A pack
     without the new kinds never reaches the new code.
   * **Overlay table patches.** `story.c` already rewrites animation entries 18–21 and 24 while a story runs, and
     restores them on stop (`story.c:302-309`, `358-360`, `416`).
4. **Small increments.** Each feature ships with one small recorded lab story, verified in the game before the next
   feature starts.
5. **Verification tooling stays minimal.** The Phase 2 toolkit (snapshot reader, lab stories) is a test aid, not a
   production tool.

### Phase 2 — Verification (in progress, no code changes)

| Status | Item |
|---|---|
| Done | Snapshot 1: the animation, camera, mark, stage, victory and own tables ([SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md)) |
| Done | Laugh / Vince McMahon explained (ID 14 = the "dazed" file on everyone) |
| Next | The Follow-up Lab (F01–F10) plus X15, X14, X01, X09 and X10, in one recorded session (TEST_PLAN §9). It settles the names, pairs, walks, marks and new shots that Phase 3 exposes |

### Phase 3 — Expose what the engine already does (compiler only, lowest risk)

No new runtime code. Each item is a new optional JSON key or name, compiled to commands the engine already runs.

| Priority | Capability | JSON idea (sketch) | Engine basis | Needs first |
|---|---|---|---|---|
| P0 | Correct animation names | `laugh` → `dazed` (old name kept as an alias, with a warning); names for 1, 31–36, 40 and the IDs F03–F05 name | Snapshot 1 table | F01, F03–F06 |
| P0 | Two-man stock moves | `{"pair": "stunner", "who": [a, b]}` → both actor commands in one frame on aligned marks | IDs 32 + 33, 31 + 36 | F02 |
| P0 | Timed bubbles, silent holds | `"say": …, "auto": 180`; `"hold": 60` | `0x30` frame count; a non-crowd wait | X15 |
| P0 | Belts on characters | cast `"belt": "world"` | cast part `+0xA` → `set_belt_carrier` (`lifted.cpp:134673`) | a T-INT-02 story |
| P1 | More camera shots, locked shots, glide waits | `"camera": 62`, `"lock": true`, `"wait": "glide"` (or the glide length from the table) | the 37 unused moves; actor mask 0; `6M FF` | F08–F10 |
| P1 | Named extra positions and paths | spots for marks 11 / 12, 29–32, 82 / 83; `"walk": {"via": [24, 28]}`; `"hide": true` (mark 98) | mark table; waypoint walks | F06, F07 |
| P1 | Other venues' stage sets as backdrops | `"place": "stage of wrestlemania"` | raw places 9–15 | X01 |
| P2 | Entrance effects by name | `"effect": "pyro"` | effects 5, 6, 10 | X09, X10 |

### Phase 4 — Custom camera and custom positions (small mod changes)

| Priority | Capability | Mechanism | Evidence | Risk |
|---|---|---|---|---|
| P0 | **Custom camera position and look-at** per shot | New scene op calling the existing `story_cam_cut` (`story.c:748`). JSON `{"camera": {"eye": [x, y, z], "look": [x, y, z]}}` | Used in production for the Titantron and announce-table shots | Low |
| P0 | **Custom character positions** | New scene op that writes a spare mark slot (x, y, z, facing) in the mark table (`0x801259AC`, RAM, like the animation table), then an ordinary actor command on that mark. JSON `"at": [x, z, facing]` | `put_scene_slot_on_mark` reads the table each time (`lifted.cpp:134375`). Marks 13–23 are mostly duplicate positions far from every set: a likely scratch area (to be confirmed) | Low–medium |
| P1 | **Custom movement paths** | Consecutive spare marks + the waypoint walk. JSON `"walk": {"path": [[x, z], …]}` | Interpreter look-ahead (RAW §5.1); F06 verifies the stock path first | Medium |
| P1 | **Custom camera moves** (glide between two framings, slow push-in, orbit) | Per-frame camera interpolation in the mod's scene hook | New code on the same camera state as `story_cam_cut` | Medium |
| P2 | Camera shake | A per-frame offset in the same hook | The match's set shake is not reachable from scenes (EFFECTS §4) | Low |

### Phase 5 — Animations, moves and props (mod table patching)

| Priority | Capability | Mechanism | Evidence | Needs first |
|---|---|---|---|---|
| P0 | **Imported gameplay animations**: any of the game's own animation files in a scene | New scene op that writes a per-actor scratch entry of the scene animation table (value = file number, flags), then the actor command uses that entry. JSON `"do": {"file": "rock bottom"}` or a name list | `actor_animation_file` plays any absolute value `0x2DD9`–`0x4C02` (`lifted.cpp:74332`). The taunt redirect precedent. Candidate scratch entries: 25, 42, 54 (they only stand) | **A move → animation-file catalogue**: the game's move records (file `0x69`, as `native_test/tools/export.py` uses). Read it with a snapshot-reader extension, not by trial |
| P0 | **Synchronized wrestling moves** (attacker + receiver) | The two files of a move on two actors, in one frame, on positions with the move's offset (Phase 4 positions) | Stunner pair (F02); move records pair attacker / receiver files (`suplex` / `suplex_d`, `rockbottom` / `rockbottom_d`, export.py) | F02, the catalogue |
| P1 | **Props in hand** (chair, other match objects) | The scratch entry's flag bits 0–4 choose the object kind shown in the actor's hands | `lifted.cpp:136486-136489`, `update_story_scene_actor` `177756-177764` | A list of object kinds (5-bit field) |
| P2 | Reactions to moves (sell, get up) | Stock files from the same catalogue (getting-up files, `lifted.cpp:77029` header) | | the catalogue |

**Not planned:** brand-new animation data (motion that is not in the game). It needs the animation format and a mod
file loader. It stays a research spike, considered only if the game's own several thousand animation files fall short.

### Phase 6 — Environments

| Priority | Capability | Mechanism | Evidence | Risk |
|---|---|---|---|---|
| P0 | **New backstage locations** (first: the Commissioner's Office) as a **re-dressed backstage set**. A story picks the room; the base set's marks and shots keep working | Extend the close-scene redirection (`arena_close`, `arena.c:365-379`) to backstage indices 10–14 (`arena.c:4-6`) | The mod already swaps these tables for arena close-ups | Medium (REQUIRES IN-GAME TEST on a backstage index: prototype with a placeholder room first) |
| P0 | Original NMU low-poly art for each room | Meshes in the format the mod already packs (AKI-format parts, `mod/gen/arenas_entrance.py`) | | Art effort; no game assets redistributed |
| P1 | Room-specific positions and cameras | Phase 4 custom positions and camera | | Low once Phase 4 exists |
| P2 | Set dressing on existing sets (desk, logo, belt on a table) | Mod-drawn overlay models (`announce.c` / `tron.c` precedent) | | Medium-high (depth sorting) |

Many custom rooms are possible: each is shown in place of a backstage set when the story asks for it. **Not
planned:** new stage IDs (25+). Several engine-level checks refuse them (CUSTOM_ENVIRONMENTS §3 Option D).

### Phase 7 — Audio, lighting and visual effects

| Priority | Capability | Mechanism | Evidence | Risk |
|---|---|---|---|---|
| P0 | **Custom music** in scenes | Reuse the mod's folder-theme audio path (`media_song_for_folder`, `media.c:528`) behind a scene op. JSON `"music": "nmu_theme"` | Custom entrance themes already play | Medium |
| P1 | **Lighting**: dim, colour, blackout per scene | Change the target of the per-frame `ease_light_colour(0x80, 0x80, 0x80, …)` (`lifted.cpp:136794-136806`) from the mod | Hook point known; effect on the sets UNKNOWN | Medium (a prototype story decides) |
| P1 | More sound effects | A scene op calling the game's sound function with other sound IDs (effects 0–2 use it for `0x15`, `0x49`, `0x4A`) | A catalogue of sound IDs is needed | Low–medium |
| P2 | Screen tint, flashes | The front-end tint follows the light colour (`lifted.cpp:76212` header) | | Low |

### Phase 8 — Further enhancements (only if justified)

| Item | Status |
|---|---|
| A scene-only story node (a segment with no match), inside Story Mode | Feasible as a mod flow change; optional (DIRECTOR_MODE_FEASIBILITY, Path 3, without a separate mode) |
| Accessories that are not hand objects (glasses, jackets) | UNKNOWN: costume data, not a scene feature |
| More than 4 characters on screen | NOT SUPPORTED: the scene's per-actor arrays (actor slots 0–3, their walk targets 4–7) are sized for 4 |
| New animation data | Research spike (see Phase 5) |
| A standalone player, editor or Director Mode application | **Out of scope** (objective, §7.0) |

### Suggested order of work

1. **Phase 3** in two or three small releases, each with its own regression gate and lab story.
2. **Phase 4:** the camera and positions everything else builds on.
3. **Phase 5:** start with the move-record catalogue, read from a snapshot.
4. **Phase 6:** begin with a placeholder office to prove the redirection.
5. **Phase 7.**

Every phase starts only on NMU's go-ahead.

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

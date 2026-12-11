# Raw Scene Command Reference

The Story Mode scene engine runs a list of 4-byte commands. This document lists every opcode the interpreter
knows, how its bytes are read, how it waits, and which commands are dangerous.

Primary source: `run_scene_commands` (N64 `0x8010D29C`), `exe/WWFNoMercyRecomp/src/game/lifted.cpp:134800`, and
`wait_scene_command` (N64 `0x8010DF98`), `lifted.cpp:137096`. Both are m2c-converted, non-matching decompilations
that were random-tested against the original (200,000 inputs, "no difference", per their header comments).

Tags are explained in [README.md](README.md#classification-legend).

## 1. Command format

```
byte 0   : high nibble = opcode, low nibble = actor / sub-op / flags  ("lo" below)
byte 1   : wait   0x00 = no wait, 0x01..0xFE = that many frames, 0xFF = until done or until A
bytes 2-3: u16 big-endian parameter ("param"); byte 3 alone is its low byte
```

**[SOURCE VERIFIED]** `lifted.cpp:134881-134884` reads byte 0 and byte 1. Each handler reads its param at `+2`.
Commands live in ovl_b at `0x80125CF8` (`scene_script_commands`); a scene starts at a command index
(`lifted.cpp:134870-134871`: `position * 4 + 0x80125CF8`).

Frame rate: the stories README states "60 a second" (`mod/stories/README.md:255`). **[DOCUMENTED]**

**Notation (erratum, Phase 2).** Opcode names write the low nibble as a letter: `0x1P` (place P), `0x3K`, `0x4N`,
`0x5E`, `0x6M`, and `0x2A` for the actor command, where **A stands for the actor number 0–3**. Because A is also a
hex digit, `0x2A` must not be read as a byte: the actor command's byte 0 is `0x20`–`0x23` (`0x2N` below). Phase 1
examples that wrote raw bytes `2A …` / `2B …` for "actor A / actor B" were wrong and are corrected to `20 …` /
`21 …` in this file, INTERACTION_REFERENCE.md and TEST_PLAN.md. A raw `2A` byte is actor 10, which §5.3 lists
as dangerous.

## 2. How the interpreter runs

* `run_scene_commands(position)` resets the scene's per-call state (running effect -1, light ease step 4, question
  text, text, frame counter, fade target 0, fade step 0x10: `lifted.cpp:134872-134879`), then executes commands in
  order **until one of them waits** or the script ends. **[SOURCE VERIFIED]**
* A command waits when `scene_skipped == 0` and its wait value is non-zero (`lifted.cpp:135162-135176`). The
  waiting command's byte 0 is stored in `scene_waiting_command` and the wait count in `scene_wait_count`
  (`0xFF` becomes -1). **[SOURCE VERIFIED]**
* Every frame, `wait_scene_command` decides when the wait ends (`lifted.cpp:137096`). The sequencer
  `play_scene_script` (`lifted.cpp:138397`, sequence `0x2A`) then calls `run_scene_commands` again from the next
  command. **[SOURCE VERIFIED]**
* Some opcodes force their own wait value (see the table). **[SOURCE VERIFIED]**

## 3. Opcode table

| Op | Name | Layout | What it does | Wait | Source | Tag |
|---|---|---|---|---|---|---|
| `0x00` | END | `00 xx xxxx` | Ends the script. When the scene is being skipped it also forces a full fade (`scene_fade_target = screen_fade = 0xFF`). | — | `lifted.cpp:135048-135055` (`block_79`) | SOURCE VERIFIED |
| `0x1P` | PLACE | `1P WW TTTT` | Sets `match_rules = 0x200000`, `match_flags = 0`, clears the on-screen mask, applies transition `T`, then `set_scene_stage(scene)`. Scene index: P 0–5 → P; 6 → venue + 6 (the match arena's stage); 7 → venue + 0x10 (its ring); 8 → venue + 0x10 with `match_flags = 0x10000` (the ring without the announce table / cage flag); **9–15 → P (undocumented)**. | byte 1 | `lifted.cpp:134891-134941` | SOURCE VERIFIED |
| `0x2N` | ACTOR | `2N WW MMNN` | Actor N (0–3; byte 0 is `0x20`–`0x23`) goes on screen, scene animation `NN` (byte 3), mark `MM` (param >> 8). Animation flags `& 0x700` → an entrance (`start_scene_entrance`); otherwise the actor is put on the mark; flags `& 0x800` → a walk (see §5). | byte 1; 0xFF = until the animation (or walk) ends, or A | `lifted.cpp:134963-135017`, wait `137187-137210` | SOURCE VERIFIED |
| `0x3K` | TEXT | `3K WW TTTT` | Text box kind K, text id T. Compiler uses K = 0 (speech bubble, top) and K = 2 (narration page on black). K = 3 / 4 "bottom" per notes. | byte 1; 0xFF = until A; n = closes after n frames | `lifted.cpp:134957-134962`, wait `137157-137184` | SOURCE VERIFIED (kinds 3/4: DOCUMENTED) |
| `0x4N` | QUESTION | `4N xx TTTT` | A question with N options (the last N lines of text T). Text box kind = N \| 0x80. The answer (0-based) goes to `scene_choice` `0x80097ED2`. | **forced 0xFF** (the wait byte is ignored) | `lifted.cpp:134943-134955`, answer `137272-137299` | SOURCE VERIFIED |
| `0x5E` | EFFECT | `5E WW xxxx` | Effect E (0–15). See [EFFECTS_REFERENCE.md](EFFECTS_REFERENCE.md). | effects 0, 1, 2, 7, 8: **never** wait (forced 0); others: byte 1 | `lifted.cpp:135103-135160`, per-frame `137300-137346` | SOURCE VERIFIED |
| `0x6M` | CAMERA | `6M WW SSSS` | Resets the shot memory, then `scene_shot = M` (bit mask of actors 0–3 to look at), `camera_focus_blend = 0`, `scene_shot_camera_arg = S` (the shot ID). See [CAMERA_REFERENCE.md](CAMERA_REFERENCE.md). | byte 1; 0xFF = until the camera move ends, or A | `lifted.cpp:135033-135044`, wait `137247-137259` | SOURCE VERIFIED |
| `0x7F` | CONDITION | `7F NN PPPP` | Calls `scene_condition` (N64 `0x8010D1E0`, patched to `story_scene_cond`). When it answers non-zero, the next **NN** commands are skipped. `0xF000 \| k` params are the mod's scene ops (§6). | none (`block_58`) | `lifted.cpp:135021-135032`; `mod/src/story.c:771-833` | SOURCE VERIFIED |
| `0x80` | PARTICIPANTS | `80 xx PPPP` | `set_story_participant(cast[P & 7], cast[(P >> 3) & 0xE >> 1])`; `P & 0xF == 0xF` → (0, 0). | none (forced 0) | `lifted.cpp:135086-135101` | SOURCE VERIFIED |
| `0x9X` | CHAMPION | `9X xx PPPP` | `story_champion[X] = cast_names[P] & 0xFFF`; `story_cast_costumes[X] = (cast_names[P] >> 12) & 3`. | none (forced 0) | `lifted.cpp:135074-135084` | SOURCE VERIFIED |
| `0xA0` | MONEY | `A0 WW PPPP` | New total = story money + P (bit 15 set: + P − 0x10000, i.e. a negative amount). Shows the money panel (`set_scene_panel_set(0xB)`); the counter runs ±10 a frame toward the total. | **always waits** (forced): ends when the counter has reached the total and A is pressed; A during the count jumps to the total | `lifted.cpp:135056-135072`, wait `137232-137246` | SOURCE VERIFIED |
| `0xB0`–`0xF0` | — | | Not handled: treated as END. | — | `lifted.cpp:135046-135055` | SOURCE VERIFIED |

Compiler use: `mod/gen/storyc.py` and `exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp` emit only `0x00`, `0x1P`,
`0x2A`, `0x30`, `0x32`, `0x4N`, `0x5E`, `0x6M` and `0x7F` (`storyc.py:271-479`). **Opcodes `0x80`, `0x90`, `0xA0`
are never emitted**; they can only be reached with `"raw"`. **[SOURCE VERIFIED]**

## 4. Wait rules in detail (`wait_scene_command`)

| Waiting op | Count n (1–254) | 0xFF | Can A skip it? | Source |
|---|---|---|---|---|
| `0x2A` actor | n frames | animation finished (`scene_actor_frames_left <= 0`), or a walk's last waypoint reached | **Yes**, always | `lifted.cpp:137185-137210` |
| `0x30` text | closes after n frames | until A | — (A is the advance) | `lifted.cpp:137157-137184` |
| `0x4N` question | (forced 0xFF) | until A on an option | D-pad moves, A picks | `lifted.cpp:137261-137299` |
| `0x5E` effect | n frames, **A ignored** | until A; effect 4 also ends when the video ends | only with 0xFF | `lifted.cpp:137215-137226`, `137306-137311` |
| `0x6M` camera | n frames | until the move ends | **Yes**, always | `lifted.cpp:137247-137259` |
| `0xA0` money | (ignored) | (ignored) | A completes the count, then A ends it | `lifted.cpp:137232-137246` |
| others (`0x1P` …) | n frames | until A | Yes | `lifted.cpp:137227-137231` (`block_60`) |

**[SOURCE VERIFIED]** The actor wait reads the actor as `command & 3` (`lifted.cpp:137187`), so a wait on an
actor nibble above 3 checks the wrong actor.

**Skipping:** when a wait ends because the player pressed A and the call is skippable, `scene_skipped = -1`
(`lifted.cpp:137352-137354`). While `scene_skipped` is set, no command waits (`lifted.cpp:135162`), so the rest of
the scene runs through in one frame. **[SOURCE VERIFIED]** Whether a given story makes its scenes skippable
depends on the caller. **[UNKNOWN]** for each context.

## 5. Undocumented behaviour of `0x2A` / `0x2N` (actor)

### 5.1 Walks with waypoints

For an animation with flag `0x800` (walk 10, run 22), the interpreter **looks at the next command**
(`lifted.cpp:134990-135013`):

* If the next command has the **same byte 0** and the **same animation byte**, it is consumed. Its mark becomes the
  final mark, and `entrance_actor_phases[a] = final_mark − first_mark`.
* The walk target slot (`slot a + 4`) is put on `mark + 1`. Each time the actor reaches its target, the per-frame wait
  moves the target to the next mark (`mark + 2`, `mark + 3` …) until the final mark (`lifted.cpp:137192-137201`).

So `20 FF 460A` followed by `20 00 490A` should walk actor 0 through marks 0x47, 0x48 and 0x49. The marks must be
**consecutive in the mark table**. The compilers only ever emit one command, so this is reachable with `raw` only.
**[SOURCE VERIFIED] mechanism, [REQUIRES IN-GAME TEST] for the path it takes.**

### 5.2 Animation byte range

Byte 3 can hold 0–255, but the animation table (`0x8012588C`) has 61 entries (0–60). The compilers refuse values above
60 (`storyc.py:530-533`). A raw command with 61 or more reads past the table into the camera height table (`0x80125980`)
and the victory-scene table. **[SOURCE VERIFIED] (out-of-range read), effect [UNKNOWN]. Do not use.**

### 5.3 Actor nibble range

The low nibble selects arrays with **four** entries (`scene_actor_animations`, `actor_marks`, …) without a bounds
check (`lifted.cpp:134965-134978`). Actor 4–15 writes past them into neighbouring scene state, and `slot a + 4` reaches
other actors' walk targets. **[SOURCE VERIFIED] (no bound). Dangerous.**

## 6. Scene ops (`0x7F` with param `0xF000 | k`)

The mod's `story_scene_cond` (`mod/src/story.c:771`) intercepts `0x7F` commands whose param is `0xF000 | k`,
when a custom story is running and flag bit 3 of byte 0 is clear. `k` indexes the pack's scene-op table (8 bytes each:
kind, count, first, arg). **[SOURCE VERIFIED]**

| Kind | Name | Effect | Skips next NN? | Source |
|---|---|---|---|---|
| 1 | `SO_COND` | Runs a story condition. Lo bit 0 = skip when it fails ("then"); bit 2 = reuse the previous answer ("else"). | yes, by the answer | `story.c:817-829` |
| 2 | `SO_SET` | Applies variable / role sets. | no | `story.c:779` |
| 3 | `SO_STORE` | Stores the last answer + 1 in a variable. | no | `story.c:816` |
| 4 | `SO_TRON` | Titantron close-up of the arena's screen (`story_cam_cut`), or the full-screen cut via effect 4, or bubble only. `arg & 0x80` ends it; `& 0x40` = on the stage. | depends | `story.c:787-814` |
| 5 | `SO_CAM` | JR and King close-up (`story_cam_cut` at table + (0, 110, 330)); skips the next command (the fallback ring shot) when it works. | yes when built | `story.c:781-786` |

The **game's own** `0x7F` tests (no `0xF000` param), from `story.c:826-833`, are:

| byte 0 low nibble | Test |
|---|---|
| bit 3 set (`0x78`–`0x7F`) | `scene_choice` (`0x80097ED2`) == param |
| bit 3 clear, param top nibble 0 | `story_champion` (`0x80097EEC`) == param & 0xFFF |
| bit 3 clear, param top nibble 1 | the story participant (`0x80097EF0`) == param & 0xFFF |
| bit 3 clear, param top nibble 2–14 | cast name `(top − 2)` (`0x800BD900`) == param & 0xFFF |
| bit 0 | inverts the result |

When the test holds, the next byte-1 commands are skipped (bit 0 inverts this). Compiler: `0x79` = "then" (skip
unless choice), `0x78` = "else" (`storyc.py:415`). **[SOURCE VERIFIED]**

## 7. Dangerous and unsupported commands

| Command | Risk | Evidence | Tag |
|---|---|---|---|
| Actor nibble 4–15 on `0x2A` | Writes past 4-entry arrays | §5.3 | SOURCE VERIFIED |
| Animation 61–255 | Reads past the animation table | §5.2 | SOURCE VERIFIED |
| Mark 99–255 (`0x2A` param high byte) | Reads past the 99-entry mark table (`0x801259AC` + 8 × mark, ends at `0x80125CC4`) into the scene-text range table and then the scripts: the actor lands at garbage coordinates | `lifted.cpp:134375-134389`; `0x80125CC4` per `lifted.cpp:12088` | SOURCE VERIFIED |
| PLACE 9–15 | Loads whatever `scene_stage_by_scene[9..15]` holds (other venues' stage sets). Probably safe, but stage contents are ROM data. | `lifted.cpp:134905-134906`, `136518` | REQUIRES IN-GAME TEST |
| A scene index whose stage is ≥ 25 while a build is pending | Crash (fixed by hook) | `mod/recomp/hooks_recomp.c:95-114` | SOURCE VERIFIED |
| `0x7F` with an arbitrary NN | Skips any number of commands, including END | `lifted.cpp:135027-135031` | SOURCE VERIFIED |
| `0x80`, `0x90`, `0xA0` | Change story state: participant, champion record, money. Harmless in a scene, but they alter the running story's save data. | §3 | SOURCE VERIFIED |
| `0xB0`–`0xF0` | End the script (no new function) | §3 | SOURCE VERIFIED |
| `0x6M` with an unknown shot | The camera does not move (no table entry) | `lifted.cpp:68752` (`move_menu_camera`) | SOURCE VERIFIED |
| Effects 11–15 | Do nothing at start; no per-frame branch | `lifted.cpp:135106`, `137302` | SOURCE VERIFIED |
| Effect 4 outside the arena | Plays the Titantron video full-screen; a man with no video: the compiler skips the effect | `story.c:808-814` | DOCUMENTED / SOURCE VERIFIED |

No opcode was brute-forced. All opcodes above come from reading the interpreter's dispatch, which has no other cases.

## 8. Safe raw recipes (candidates for testing)

These follow from the source. None has been tried in the game.

| Purpose | Raw | Notes |
|---|---|---|
| Hold 60 frames, with the crowd cue | `53 3C 0000` | Same as the compiler's `wait` step |
| Locked camera shot (no tracking) | `60 00 0052` | Hall wide shot 82, actor mask 0 (see CAMERA_REFERENCE §5) |
| Wait for a camera glide to finish | `60 FF 004E` | Shot 78, wait until the move ends |
| Effect 6 (lights) for 120 frames | `56 78 0000` | Stage / ring use expected; backstage result unknown |
| Cut to the stage of venue index (P − 6) | `19 00 0002` … `1F 00 0002` | See LOCATION_REFERENCE §3 |
| Two-leg walk | `20 FF 460A`, `20 00 490A` | Actor 0; marks 70 → 73 must be consecutive |

Each must be checked with the test plan before production use.

# Visual and Audio Effects Reference

Effects, fades, lighting, music, sound effects, Titantron video and dialogue-free sequences in Ultimate No Mercy
0.87.0's scene engine. Tags: see [README.md](README.md#classification-legend).

## 1. The effect command

```
5E WW xxxx      E = effect 0..15, WW = wait (ignored by effects 0, 1, 2, 7, 8)
```

Start-up actions: `run_scene_commands`, `lifted.cpp:135103-135160`. Per-frame actions while a command waits:
`wait_scene_command`, `lifted.cpp:137300-137346`. Both **[SOURCE VERIFIED]**.

`scene_running_effect` is set to E and stays set **until the next call of `run_scene_commands`** (which resets it to
-1, `lifted.cpp:134872`). So an effect followed by commands that do not wait keeps running its per-frame action
during the wait of a **later** command in the same batch, for example during a speech bubble. **[SOURCE VERIFIED]**

| E | At start | Every frame while waiting | Waits? | JSON | Tag |
|---|---|---|---|---|---|
| 0 | Fade to black: `screen_fade = 0xFF`, fade step `0x30`; menu sound `0x15` | — | never | `"effect": 0` | SOURCE VERIFIED |
| 1 | Menu sound `0x4A` | — | never | `"effect": 1` | SOURCE VERIFIED |
| 2 | Menu sound `0x49` | — | never | `"effect": 2` | SOURCE VERIFIED |
| 3 | — | Crowd cue `0x4F` (`play_crowd_cue`) | byte 1 | **`"wait": n`** compiles to `53 nn 0000` | SOURCE VERIFIED |
| 4 | `scene_song = 0x37`; `select_entrance_video(0x20)` (patched: `media_video_select` → the story's Titantron video, `mod/src/media.c:410-411`) | Steps the video's keyframe track; with wait 0xFF, ends when the video ends | byte 1 | via `"tron"` | SOURCE VERIFIED |
| 5 | `set_up_entrance_effects(stage, 0, 8)` | At frame 230: `trigger_effect_group(0)`, then stops | byte 1 | `"effect": 5` | SOURCE VERIFIED (look: REQUIRES IN-GAME TEST) |
| 6 | `set_up_entrance_effects(stage, 0, 5)`; light ease step 8 | Every 4th frame, 1 in 4 chance: two random effect groups 0–31 | byte 1 | `"effect": 6` | SOURCE VERIFIED (look: REQUIRES IN-GAME TEST) |
| 7 | `scene_song = 7` (backstage scene music on) | — | never | `"music": "on"` | SOURCE VERIFIED |
| 8 | `scene_song = 0` (music off) | — | never | `"music": "off"` | SOURCE VERIFIED |
| 9 | `scene_song = 0` | At frame 40: `scene_song = 0x3E` | byte 1 | `"effect": 9` | SOURCE VERIFIED (song 0x3E: UNKNOWN) |
| 10 | `set_up_entrance_effects(stage, 0, 0xA)` | — | byte 1 | `"effect": 10` | SOURCE VERIFIED (look: REQUIRES IN-GAME TEST) |
| 11–15 | nothing (`scene_running_effect` only) | nothing | byte 1 | `raw` only | SOURCE VERIFIED |

Notes:

* Effects 5, 6 and 10 use the entrance-effects system (`set_up_entrance_effects`, N64 `func_8011D2F8`, and
  `trigger_effect_group`, `lifted.cpp:176206`). The decompilation itself says "What it shows isn't established"
  (`lifted.cpp:166907`). They are presumably the pyro / light cues of the arena entrances, and what they show in a
  backstage set is unknown. **[REQUIRES IN-GAME TEST]** (TEST_PLAN T-FX-01)
* The compiler accepts effects 0–10 (`storyc.py:475`); 11–15 need `raw` and do nothing.
* Waiting on an effect with a frame count **cannot be skipped with A**; with 0xFF it waits for A
  (`lifted.cpp:137215-137226`). **[SOURCE VERIFIED]**

## 2. Fades and transitions

### 2.1 The PLACE transition (`1P WW TTTT`, param T)

| T | Engine action (`lifted.cpp:134913-134938`) | Compiler | Tag |
|---|---|---|---|
| 0 | fade step `0x40`, `screen_fade = -0xFF` | `"fade": 0` | SOURCE VERIFIED |
| 1 | `screen_fade = 0xFF` | `"fade": 1` | SOURCE VERIFIED |
| 2 | `screen_fade = -0xFF` | default (`"fade"` omitted) | SOURCE VERIFIED |
| 3 | `start_fade_from_full_b()` | `"fade": 3` | SOURCE VERIFIED |

`"fade"` on a `place` step is accepted by the compiler (`storyc.py:325`) and the schema, but the authoring
guide does not mention it. What each value looks like (black vs white, fast vs slow) is **[REQUIRES IN-GAME TEST]**
(TEST_PLAN T-FX-02).

### 2.2 Fade-out before the next place

When a waiting command ends, `scene_fade_for_next_place` (`lifted.cpp:136812`) looks ahead through commands that
do not wait. If it reaches a PLACE command, it sets the fade target from that command's transition (1 → `0xFF`, 2 →
`-0xFF`, otherwise 0; `0xFF` when skipping) with step `0x20`. After effect 4 the fade is immediate. **[SOURCE VERIFIED]**

### 2.3 Other fades

| Effect | How | Tag |
|---|---|---|
| Fade to black, mid-scene | Effect 0 | SOURCE VERIFIED |
| Narration on black | Place 0 + text kind 2 (`narrate`) | SOURCE VERIFIED |
| Letterbox | `set_scene_stage` puts the letterbox bars to full (`intro_set = 0x3FF`) when a new set is built (`lifted.cpp:136524`) | SOURCE VERIFIED (look: REQUIRES IN-GAME TEST) |
| Cross-dissolve between shots | No | NOT SUPPORTED |
| Flash to white | Possibly transition 1 or 3 | REQUIRES IN-GAME TEST |

## 3. Lighting

* Every scene frame calls `ease_light_colour(0x80, 0x80, 0x80, light_ease_step)` (`update_scene_view`,
  `lifted.cpp:136794-136806`). The scene light always eases toward neutral grey; only the **speed** changes (4 by
  default, 8 with effect 6). **[SOURCE VERIFIED]**
* No scene command sets a light colour, dims the set or turns the lights out. The authoring guide lists "lights
  out" as not possible (`mod/stories/README.md:210-211`). **[NOT SUPPORTED]**
* A mod could change the target colour (the call's arguments) for a story. That is a mod change. **[SOURCE VERIFIED]
  hook point, [UNKNOWN] effect on the sets.**

## 4. Camera shake and screen effects

| Effect | Status | Tag |
|---|---|---|
| Camera shake | No scene command. The match code shakes the **stage set** (`start_arena_shake`, `func_8001B080`; `arena_shake_frames` `0x8007D794`; ±2 offsets, `lifted.cpp:10272-10273`, `10934-10935`). Not reachable from a scene. | NOT SUPPORTED |
| Slow motion, freeze frame | No command | NOT SUPPORTED |
| Pause during a match bubble | "a pause for a bubble (it would be a 2D overlay)" is not possible | DOCUMENTED (`mod/stories/README.md:210-211`) |
| Screen tint | The front end sets a screen tint from the light colour each frame (`lifted.cpp:76212` header) | SOURCE VERIFIED (no command) |

## 5. Music

| Source | Values | Tag |
|---|---|---|
| `play_scene_music` (`lifted.cpp:138367-138371`): every frame plays `scene_song` with `func_80017C64(song, 0x20, 0x50)`; 0 stops it; below 0 nothing | — | SOURCE VERIFIED |
| Song 7 | "the game's backstage scene music" (`"music": "on"`) | DOCUMENTED (README) |
| Song 0x37 | Set by effect 4 (the Titantron cut) | SOURCE VERIFIED (sound: UNKNOWN) |
| Song 0x3E | Set 40 frames into effect 9 | SOURCE VERIFIED (sound: UNKNOWN) |
| Entrance themes | An `entrance` / `tag entrance` on the stage plays the man's entrance with its music | DOCUMENTED |
| Custom themes from wrestler folders | `media.c` plays a man's folder theme and video at **entrances** (`media_song_for_folder`, `tron_songless_entrance`; 0.87.0 "bigshow" fix). In a scene entrance the same entrance code runs. | SOURCE VERIFIED (entrances) / REQUIRES IN-GAME TEST (scene entrances) |
| Arbitrary music in a scene | No command chooses a song other than 7, 0x37, 0x3E or none | NOT SUPPORTED |

## 6. Sound effects

| Sound | How | Tag |
|---|---|---|
| Menu sound `0x15` | Effect 0 (with the fade) | SOURCE VERIFIED (what it sounds like: UNKNOWN) |
| Menu sound `0x4A` | Effect 1 | SOURCE VERIFIED (UNKNOWN sound) |
| Menu sound `0x49` | Effect 2 | SOURCE VERIFIED (UNKNOWN sound) |
| Crowd cue `0x4F` | Effect 3 (and so every compiled `"wait"`) | SOURCE VERIFIED |
| Menu sounds `0x401`, `0x402` | Moving and choosing in a question (`lifted.cpp:137290-137297`) | SOURCE VERIFIED |
| JR / King voice clips | Not possible on a scene line | DOCUMENTED (`mod/stories/README.md:325`) |
| Any other sound | No command | NOT SUPPORTED |

**Note:** the compiler's `"wait"` step is effect 3, so **every wait plays the crowd cue each frame**. For a silent
hold, use another waiting command, for example a camera command with a frame count (`60 3C SSSS` repeats the current
shot; or a `stand` with a wait). **[SOURCE VERIFIED]** (how audible the cue is backstage: REQUIRES IN-GAME TEST)

## 7. Entrance videos (Titantron)

| Feature | Mechanism | Tag |
|---|---|---|
| Full-screen Titantron cut | Effect 4 → `select_entrance_video(0x20)` → `media_video_select` substitutes the man's own video when the story set one (`story_tron_video`, `mod/src/story.c:720-721`; `mod/src/media.c:410-411`) | SOURCE VERIFIED |
| Video on the arena's own screen | `SO_TRON`: `tron_story(v)` + `story_cam_cut` close on the screen (`story.c:794-806`; `mod/src/tron.c:505`) | SOURCE VERIFIED; DOCUMENTED as working in 8 of 10 stock arenas with screens |
| Arenas without a screen | SummerSlam, Survivor Series, Royal Rumble, Armageddon: the full-screen cut | DOCUMENTED (`mod/stories/README.md:252`) |
| Backstage | Bubble only (a compile warning) | SOURCE VERIFIED (`storyc.py:354`) |
| A man with no video | Bubble only | SOURCE VERIFIED (`story.c:808-814`) |

## 8. Dialogue-free cinematic sequences

A scene does not need any `say` step. **[SOURCE VERIFIED]** (no compiler rule requires text). Building blocks:

| Need | Use | Tag |
|---|---|---|
| Establishing shot | `place` + `cast` + `camera` | SOURCE VERIFIED |
| Hold for a time | `"wait": n` (with crowd cue) or a waiting actor / camera command | SOURCE VERIFIED |
| Action beats | `who` / `do` with `"wait"` frames | SOURCE VERIFIED |
| A walk-in | `walk` / `run` through a door | SOURCE VERIFIED |
| Scene-to-scene cut | another `place` (with `"fade"`) | SOURCE VERIFIED |
| Caption cards | `narrate` (black page) | SOURCE VERIFIED |
| Auto-advancing subtitles | `0x30` with a **frame count** closes the bubble by itself (`lifted.cpp:137181-137184`). The compiler always emits 0xFF (`storyc.py:272-273`), so this needs a compiler option. | SOURCE VERIFIED (not exposed) |
| No player input at all | Waits with frame counts end by themselves; bubbles and questions need A | SOURCE VERIFIED |
| Narration timing | Node `pages` "move on after about 5 seconds, or sooner when the player presses A" | DOCUMENTED (`mod/stories/README.md:155`) |

A fully automatic cinematic is therefore possible today **without speech bubbles**, and with bubbles once the
compiler can emit a timed `0x30`.

## 9. Open questions

| # | Question | Test |
|---|---|---|
| E1 | What effects 5, 6 and 10 show on stage, in the ring and backstage | T-FX-01 |
| E2 | What place transitions 0–3 look like | T-FX-02 |
| E3 | What songs 0x37 and 0x3E are | T-FX-03 |
| E4 | What menu sounds 0x15, 0x49, 0x4A are | T-FX-03 |
| E5 | How loud the crowd cue of `"wait"` is backstage | T-FX-03 |

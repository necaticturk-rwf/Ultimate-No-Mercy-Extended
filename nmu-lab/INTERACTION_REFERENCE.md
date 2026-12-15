# Character Interaction Reference

How many characters a Story Mode scene can hold, how they appear, move and leave, how two of them can be made
to "interact", and whether they can hold championships or objects. Ultimate No Mercy 0.87.0.
Tags: see [README.md](README.md#classification-legend).

> **Update after snapshot 1 (2026-12-15):** stock animation IDs 32 + 33 are the two halves of the Stone Cold Stunner
> and 31 + 36 a strike reversal. Marks 11 / 12 are a face-off 70 units apart, and mark 98 is likely a hiding place.
> See [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md). These are tested by LAB F02 and F07.

## 1. Character limits

| Limit | Value | Where it comes from | Tag |
|---|---|---|---|
| Actors on screen at once | **4** (actors 0–3) | `show_scene_cast` loops 4 men (`lifted.cpp:136449-136504`); `update_story_scene_actor` for all four (`lifted.cpp:76212` header); compiler: "a scene shows 4 Superstars at most" (`storyc.py:255`) | SOURCE VERIFIED |
| Different Superstars per scene, all places included | 4 | compiler (`storyc.py:251-257`); README `mod/stories/README.md:263-265` | SOURCE VERIFIED |
| Superstars **named** per scene (text only) | 8 | `fill_cast_names` fills 8 name slots (`text_cast_names`, `0x800BD900`; `lifted.cpp:88069-88075`); compiler `storyc.py:714`, `730` | SOURCE VERIFIED |
| Story cast roles | 4 (3 with a title match) | 8 role places, 4 reserved (player, partner, champion, champion2); `storyc.py:553-561`; README `mod/stories/README.md:321` | SOURCE VERIFIED |
| Titantron speaker | Does **not** count toward the 4 on screen (he is shown as video) | README `mod/stories/README.md:252` | DOCUMENTED |
| JR and King | Extra models drawn by the mod at the announce table, outside the 4 | `mod/src/announce.c` (`announce_scene`, `announce_where`, `announce.c:898-906`) | SOURCE VERIFIED |

**Raising the 4-actor limit** would need more scene-actor records (`0x318` bytes each from `*0x80106128`), more
slots in every 4-entry array (`scene_actor_animations`, `actor_marks`, the place slots `0x8015C850`), and more
draw passes. **[NOT SUPPORTED]** in the engine. A mod could draw *extra non-interactive models* the way
`announce.c` draws JR and King. That is a separate, large project. **[SOURCE VERIFIED] precedent, [UNKNOWN] effort.**

## 2. Spawning, repositioning and removing

| Action | How | Tag |
|---|---|---|
| Spawn | `0x2A` sets the actor's bit in `scene_onscreen_mask` and puts him on a mark (`lifted.cpp:134963-134978`) | SOURCE VERIFIED |
| Reposition (cut) | Another `0x2A` with a new mark: he is placed at once | SOURCE VERIFIED |
| Reposition (walk) | `walk` / `run` from a mark to the next mark(s) | SOURCE VERIFIED |
| Remove one actor | **No command.** The bit is only cleared by a PLACE command (`lifted.cpp:134912`), which clears **all** actors. Workarounds: walk him out through the parking lot's door 3 (mark 74 → 75); give him an entrance on the stage (the compiler drops him from the scene's on-screen list, `storyc.py:456`); or re-place the scene without him. | SOURCE VERIFIED |
| Hide an actor not yet used | Actors whose bit is clear are drawn hidden (`0x8000` flag, `lifted.cpp:136494-136496`) | SOURCE VERIFIED |
| Remove one actor (candidate) | Put him on **mark 98**, (0, 1000, −5000), far outside every set. He stays in the scene but should be out of view | SNAPSHOT 1 (coordinates) / REQUIRES IN-GAME TEST (LAB F07) |
| Swap who an actor is | Not inside a scene: the four men are set up once from the scene's cast (`play_scene_script` 0x29) | SOURCE VERIFIED |
| Re-cast between scenes | Story roles and `set` (`SO_SET`) change who plays a role for later scenes | DOCUMENTED |

## 3. Synchronized actions ("attacks and reactions")

The engine has **no contact, hit or reaction logic** in scenes. Actors play independent animations on their marks.
"Interaction" is choreography by **timing and placement**. **[SOURCE VERIFIED]**

How to synchronize:

* Commands with **wait 0** run in the **same frame**. `20 00 060F` (actor 0 punches) followed by `21 FF 0717` (actor
  1 doubles over, wait until done) starts both together. **[SOURCE VERIFIED]**
* A delayed reaction: give the first command a wait in frames. `20 0C 060F` then `21 00 071D` starts the fall
  12 frames after the punch. **[SOURCE VERIFIED]**
* *Erratum (Phase 2): Phase 1 wrote these as `2A …` / `2B …` for "actor A / actor B". Byte 0 is `0x20 + actor`
  with the actor 0–3, so the real bytes are `20`–`23`; `2A` would name actor 10. See RAW_COMMAND_REFERENCE §1, Notation.*
* Facing: spots 1 and 2 of each place face each other (**[DOCUMENTED]**), which is what a punch / reaction pair needs.
* Distance: fixed by the marks. A punch that does not reach is a placement problem, and the marks cannot be moved
  from JSON. **[REQUIRES IN-GAME TEST]** per place.

Candidate pairs from the named set (all **[REQUIRES IN-GAME TEST]** for how they look):

| Beat | Attacker | Receiver |
|---|---|---|
| Sucker punch | `punch` (15) | `hurt` (23) or `fall` (29), then `down` (30) |
| Big swing | `swing` (28) | `fall` (29) |
| Recovery | — | `get up` (33) |
| Face-off | `bring it` (41) | `shout` (5) or `point` (6) |
| Interview | `hold out mic` (27) | `interview` (7) or `talk` (4) |

## 4. Physical interactions

| Interaction | Status | Why | Tag |
|---|---|---|---|
| Handshake, hug, shove | No named animation. The 31 unnamed IDs may contain some (ANIMATION_REFERENCE §3). Two actors still have to be placed on marks at the right distance. | Catalogue unnamed IDs | REQUIRES IN-GAME TEST |
| Grapple, slam, suplex | Paired animations need the match engine (two wrestlers' holds, positions and timing). The scene path has no pairing code. Only stock pairs (below) or a mod redirect can show both halves | no paired-animation code in the scene path | NOT SUPPORTED (as a general feature) |
| Finisher on someone | **Stone Cold Stunner:** stock IDs 32 (attacker, file `0x37EE`) + 33 (receiver, `0x37EF`), started in the same frame on facing marks 11 / 12 (or 3 / 4). Other finishers: only by an add-on redirect of a free ID to the move's files (roadmap priority 8) | | SNAPSHOT 1 / REQUIRES IN-GAME TEST (LAB F02) |
| Strike reversal | Stock IDs 31 (reverser, `0x2E70`) + 36 (countered striker, `0x2E71`) | | SNAPSHOT 1 / REQUIRES IN-GAME TEST (LAB F02) |
| Weapon attack | A held weapon is possible (§6); a swing exists (`swing` 28). No hit or damage. | | REQUIRES IN-GAME TEST (look) |
| A weapon thrown into the ring during a match | "Not possible" per the authoring guide | `mod/stories/README.md:210-211` | DOCUMENTED |
| Referee bump or swap | No referee exists in a match | `mod/stories/README.md:317-321` | DOCUMENTED |
| Beat-down during a match | Use a match with mid-match triggers (`runin`, `end`) instead of a scene | `mod/stories/README.md:191-212` | DOCUMENTED |

## 5. Championships in a scene

The engine can show a belt on a scene actor, and the mod's compilers do not use it. **[SOURCE VERIFIED] chain:**

1. Each scene's cast is a list of story parts (12 bytes each at `0x800FBE68`). `fill_cast_names` copies the **low byte
   of the part's word at +0xA** into `story_cast_belts[i]` (`0x800BD5A2`) for the first four actors
   (`lifted.cpp:88086-88090`; field `lifted.cpp:11454`).
2. `play_scene_script` (sequence `0x29`) calls `set_belt_carrier(superstar, costume, i, story_cast_belts[i] − 1)`
   for each actor with a non-zero byte, and ORs the result, `((belt + 1) & 0x1F) << 8`, into that man's
   costume / flag word (`lifted.cpp:138505-138513`; `set_belt_carrier`, `lifted.cpp:134665-134678`).
3. Story-scene actors draw `set_belt_model(actor, actor, ((item word >> 8) & 0x1F) − 1)` (`update_story_scene_actor`,
   `lifted.cpp:177663`, `177734`). Belt numbers are 0–8; 9 and up hide it (`set_belt_model` header,
   `lifted.cpp:38032`).

The compilers write **0** in that word for every scene cast part (`storyc.py:683-685`: `part(codes, extra=0)`; scene
casts call `s.part([c])`, `storyc.py:711-712`, `733-734`). So a custom story never shows a carried belt in its scenes.
Title-match champions get belts through `set_up_story_match` for the match itself. **[SOURCE VERIFIED]**

**Exposing belts** needs a compiler change only (a `"belt"` field on a cast entry writing `belt + 1`), not an engine
change. Whether the belt shows over the shoulder, on the waist or in the hands depends on the animation. **[REQUIRES
IN-GAME TEST]** (TEST_PLAN T-INT-02).

The scene command `0x9X` (CHAMPION) only records a story champion; it does not show a belt
(`lifted.cpp:135074-135084`). **[SOURCE VERIFIED]**

## 6. Holding other objects

**[SOURCE VERIFIED] mechanism:** a story-scene actor shows match object kind `((item word >> 3) & 0x1F) − 1` in his
hands (`update_story_scene_actor`, `lifted.cpp:177756-177764`). The item bits come from **the current animation's
flags** (bits 0–4, × 8; `show_scene_cast`, `lifted.cpp:136486-136489`). Value 31 means "his own weapon" from his
looks (table `0x800F6330`). So **each scene animation carries the object it is played with**.

Consequences:

* `mic`, `interview` and `hold out mic` probably show a microphone this way. **[REQUIRES IN-GAME TEST]**
* A mod could redirect a free scene animation entry (as story.c does for taunts) to give it **any object kind**: a
  chair, a briefcase-like prop if one exists, a ladder (kind `0x19`), etc. **Mod change, no engine change.**
  **[SOURCE VERIFIED] mechanism, [UNKNOWN] list of object kinds** (their meshes are per kind at `0x80052D24`;
  `lifted.cpp:9658`).
* An object is tied to the animation, not to the actor. It disappears when the animation changes.
  **[SOURCE VERIFIED]**

## 7. Story-state commands involving characters

| Op | Effect | Tag |
|---|---|---|
| `0x80` PARTICIPANTS | Sets the story's current participant and partner from cast name slots | SOURCE VERIFIED |
| `0x9X` CHAMPION | Records a story champion (X = which, param = cast name slot) | SOURCE VERIFIED |
| `0x7F` scene ops | Role changes (`SO_SET`), answers stored (`SO_STORE`) | SOURCE VERIFIED |

None of these is needed for visual cutscenes. They change saved story state; use with care.

## 8. Open questions

| # | Question | Test |
|---|---|---|
| I1 | Distance between spots 1 and 2 in each place: does a punch connect visually? | T-INT-01 |
| I2 | How a carried belt looks in each pose | T-INT-02 (needs a pack with a belt byte) |
| I3 | Which stock animations hold which object; the list of object kinds | T-INT-03 |
| I4 | Unnamed IDs that read as handshakes, hugs or shoves | T-ANI-02: LAB F03–F05 |
| I5 | Do the stock pairs (32 + 33, 31 + 36) line up on marks 11 / 12 or 3 / 4? | T-INT-04: LAB F02 |

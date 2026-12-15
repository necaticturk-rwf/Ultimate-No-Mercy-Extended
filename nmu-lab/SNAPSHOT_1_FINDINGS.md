# Snapshot 1 Findings (runtime tables, 2026-12-15)

What the first in-game memory snapshot showed, compared with Phase 1 and Phase 2. It covers
T-ANI-01, T-ANI-01b, T-CAM-01, T-LOC-01 and T-VIC-01.

* **Source:** the user's run of `1 - Take a snapshot.bat` on Ultimate No Mercy 0.87.0 (Windows), scene LAB 00,
  report `snapshot_20261215_214317`, read by `nmu_extract.exe` (phase2-1).
* **Tag "SNAPSHOT 1":** a value read from the running game's memory. It is in-game data, **not** a visual check.
  What a value *looks like* on screen stays **REQUIRES IN-GAME TEST** until the Follow-up Lab (§8) shows it.
* **Not redistributed:** the snapshot file and the full CSVs are not in the repository. Only the facts needed to
  use the engine are quoted here.

## 1. The snapshot itself

| Check | Result | Tag |
|---|---|---|
| The QA snapshot facility works with the distributed 0.87.0 exe, no rebuild (`WCW_QUIT_AFTER` + `WCW_QA_STATE`) | Worked | SNAPSHOT 1 (in-game) |
| Front-end sequence `0x2A` (story scene); camera table `0x80124148` in use; actor records in RAM; taunt redirect active | All good | SNAPSHOT 1 |
| Lab story install and playback (LAB 00: Austin, Vince McMahon, Chyna and The Rock on ring spots 1–4) | Played | SNAPSHOT 1 (in-game) |
| Report "Warnings: 1" | A reader bug, not a game problem: value `0xFFFB` was counted as unusual. Fixed in `nmu_extract.c` (phase2-2) | SOURCE VERIFIED |

## 2. Animations (61 entries at `0x8012588C`)

**The main result:** only IDs 18–21 and 24 are relative. They are the mod's taunt redirect to entries 227–230 and
235. **All other IDs play the same animation file on every character.** So a catalogue on one Superstar covers
everybody. The Phase 1 assumption that animations must be catalogued per character type no longer holds.

| ID | Name in compilers | Value | Flags | What the value is | Tag |
|---|---|---|---|---|---|
| 0 | entrance | `0xFFFB` | `0x0200` | entrance; s16 −5 = stance | SNAPSHOT 1 |
| **1** | — | `0xFFFB` | `0x0100` | **ring entrance** (Phase 1: unnamed) | SNAPSHOT 1; look REQUIRES IN-GAME TEST |
| 2 | stand | `0x31F4` | — | | SNAPSHOT 1 |
| 3 / 6 / 7 / 27 | mic / point / interview / hold out mic | `0x31D4` / `0x31EC` / `0x31E8` / `0x31E9` | object kind 7 (3, 6, 7 also camera height #3) | object kind 7, shared by all four microphone poses: almost certainly the microphone | SNAPSHOT 1 (kinds); kind 7 = microphone inferred |
| 4 / 5 | talk / shout | `0x31F5` / `0x31ED` | camera height #3 | | SNAPSHOT 1 |
| 8 / 9 / 11 | shrug / rub face / turn away | `0x31F0` / `0x31F1` / `0x31F2` | — | | SNAPSHOT 1 |
| 10 | walk | `0x4468` | walk | | SNAPSHOT 1 |
| 12 | — | `0x333C` | `0x6000` (camera height #2, bit `0x4000`) | unknown look | F03 |
| 13 | drink | `0x31F7` | object kind 28 | | SNAPSHOT 1 |
| **14** | **laugh** | `0x313B` | `0x8000` (camera aims low) | **the match's "dazed after a move" animation** (§3) | SOURCE VERIFIED + SNAPSHOT 1 |
| 15 | punch | `0x2E54` | — | | SNAPSHOT 1 |
| 16 / 17 | fist up / arms up | `0x43F6` / `0x31CA` | — | 17 is also the winner pose of `show_winner_names` | SNAPSHOT 1 |
| 18–21, 24 | taunt 1–4, win taunt | 227–230, 235 | — | relative (the redirect); §5 | SNAPSHOT 1 |
| 22 | run | `0x2E3F` | walk | | SNAPSHOT 1 |
| 23 | hurt | `0x31F3` | — | | SNAPSHOT 1 |
| **25, 54** | — | `0xFFFB` | 54: `0x8000` | **stance (s16 −5): the actor just stands** | SOURCE VERIFIED + SNAPSHOT 1 |
| 26 | tag entrance | `0xFFFB` | `0x0400` | | SNAPSHOT 1 |
| 28 | swing | `0x3331` | bit `0x4000` | | SNAPSHOT 1 |
| 29 / 30 | fall / down | `0x3121` / `0x3127` | — | | SNAPSHOT 1 |
| **31 / 36** | — | `0x2E70` / `0x2E71` | — | **strike reversal: the reverser (wrestler state 105) and the countered striker (state 106)** (`tools/lift/names.json:18699`, `:18753`) | SOURCE VERIFIED + SNAPSHOT 1 |
| **32 / 33** | — / get up | `0x37EE` / `0x37EF` | — | **Stone Cold Stunner, attacker / receiver** (`native_test/tools/export.py:20`, from the game's move records). The alias "get up" for 33 is probably wrong | DOCUMENTED + SNAPSHOT 1 |
| **34, 40** | — | `0x2E0C`, `0x4469` | **walk** | **two more walk types** (40 is the file after walk `0x4468`) | SNAPSHOT 1; look: F06 |
| 35, 37, 38, 39 | — | `0x3126`, `0x325F`, `0x43CF`, `0x43CE` | 37, 38: `0x8000` | unknown look | F03 |
| 41 | bring it | `0x43E4` | — | | SNAPSHOT 1 |
| **42** | — | `0x31F4` | — | **the same as 2 (stand)** | SNAPSHOT 1 |
| 43–53, 55–60 | — | `0x4443`–`0x4448`, `0x4453`–`0x4457`, `0x444D`–`0x4452` | `0x8000` on all but 46 | a block of 17 related animations; the camera aims low, so they are likely low poses (kneel, sit, lie). Unknown look | F04, F05 |

The flags give these facts:

* **Objects:** only IDs 3, 6, 7, 27 (kind 7) and 13 (kind 28) hold an object. All others hold nothing.
* **Entrances:** only IDs 0, 1 and 26 start an entrance.
* **Walks:** only IDs 10, 22, 34 and 40 are walks.

**[SNAPSHOT 1]**

## 3. The Vince McMahon "laugh" problem: explained (visual confirmation pending)

| Phase 1 hypothesis | Verdict |
|---|---|
| H1: ID 14 is relative and Vince's own table differs | **Refuted.** ID 14 is absolute (`0x313B`); every character plays the same file. **[SNAPSHOT 1]** |
| H2: the same animation on everyone, and it reads as a collapse | **Supported.** File `0x313B` is the gameplay animation of wrestler state 46, `wrestler_state_46_dazed_after_move` (`lifted.cpp:77029` header, `77132-77141`; `tools/lift/names.json:17075-17077`). The entry also carries flag `0x8000` (camera look point low), as a sinking animation would. **[SOURCE VERIFIED]** |
| H3: Vince's stance tables | Not needed: ID 14 does not use the stance path. |

**Conclusion:**

* The name `laugh` is a **misleading alias**. ID 14 is a dazed stagger or collapse on **every** Superstar, not
  only on Vince.
* Fix it in Phase 3 by renaming it in the compilers (e.g. `dazed`), keeping `laugh` as a deprecated alias.
* No true laugh animation is known yet. If one exists among the stock IDs, it is among the unnamed ones that
  F03–F05 catalogue.
* **Until then: do not use `laugh` in NMU stories.**
* **Visual confirmation:** LAB F01 (Austin and Vince side by side, 4 codes).

## 4. Camera moves (table at `0x80124148`, 231 entries)

* **All 44 documented shots are in the table, all played forward.** For each one the table also shows whether it is
  a cut or a glide, and how long it takes. **[SNAPSHOT 1]**
* **Glides among the documented shots:**

  | Shot | Motion | Frames |
  |---|---|---|
  | 57, 63 (ring) | straight glide | 182 |
  | 74 (stage) | spline | 184 |
  | 77, 83 (hall doors) | glide | 272 |
  | 82 (hall default) | glide | 182 |
  | 97 (pool) | glide | 182 |
  | 112 / 113 / 114 / 115 (parking) | glide | 152 / 52 / 182 / 182 |
  | 118 (boiler) | glide | 182 |

  All other documented shots are cuts. The ring's default `"wide"` shot (63) is a 3-second glide.
* **Waiting for a glide:** a `"wait"` step of the glide's frame count gives the same result as a glide-wait. So
  T-CAM-05 (raw `60FF…`) is not needed for production.
* **37 more scene moves start from page `0x37`.** No compiler uses them. They are listed below with the motion
  and frame count read from the table. **[SNAPSHOT 1]** Page `0x89` (137), the title card, was already known.

  | Shots | Numbered among | Motion (frames) |
  |---|---|---|
  | 56, 62, 64, 66, 68, 69, 70, 72 | ring | 56 glide 182; **62 spline 1152 (19 s, 10 points)**; 64 spline 364; 66, 68, 70 cuts; 69 spline 184; **72 spline 480 (8 s sweep, x +650 → −650)** |
  | 80, 85 | hall | glides 182 |
  | 88, 90, 91, 92, 95 | locker room | 90 cut; others glides 182 |
  | 100, 102, 104, 105 | pool hall / hall | 100, 102, 104 cuts; 105 glide 182 |
  | 110, 116 | parking lot | 110 glide 182; 116 cut |
  | 121–136 | after every place's own shots: place unknown | cuts, except 122 and 125 (402), 127 (602), 128 (482), 131 (262), 133 (242) |

* **Places:**
  * Camera positions are in each set's own coordinates, so a shot's place cannot be read from the table. A
    geometric fit against the marks matched only 13 of the 44 known shots and was discarded.
  * "Numbered among" is an inference from the numbering. **[UNKNOWN]** until LAB F08–F10 show each shot.
* These are entries of the game's own table, not guessed IDs. Testing them is not brute-forcing.
  `storycheck.py` allows exactly these 37 besides the 44.

## 5. Characters' own tables (T-ANI-01b)

| Superstar | 227 | 228 | 229 | 230 | 235 (win) |
|---|---|---|---|---|---|
| Steve Austin | `0x43F8` | `0x43F8` | `0x43F8` | `0x43F9` | `0x443B` |
| Vince McMahon | `0x440B` | `0x4404` | `0x440E` | `0x43F8` | `0x4437` |
| Chyna | `0x43FF` | `0x43FF` | `0x43FF` | `0x4415` | `0x42BF` |
| The Rock | `0x441D` | `0x4423` | `0x42D1` | `0x4424` | `0x42CF` |

* Vince's taunt entries are filled (not empty). His `taunt 4` is Austin's `taunt 1` file.
* Austin's and Chyna's `taunt 1`, `2` and `3` are the **same** animation. Only `taunt 4` and `win taunt` differ.
* So for story writing, at most two distinct taunts per Superstar are reliable. Check the table per Superstar before
  scripting several taunts.
* **[SNAPSHOT 1]**

## 6. Marks (99 at `0x801259AC`)

* **Facing units: 4096 per turn.** Every value is a multiple of 512 (45°), and the largest is 3584.
* **Facing direction:** `(x, z) = (sin θ, cos θ)`. This fits every pair the table defines:
  * ring spots 1 / 2 and hall spots 1 / 2 face each other;
  * each door's start mark faces its end mark;
  * marks 24–28 each face the next.
* Both facts are inferred from data consistency, **[SNAPSHOT 1]**. Phase 1 had the units as UNKNOWN.

**Marks Phase 1 could not attribute.** All are at ring height (y 90) unless noted.

| Marks | Position | Likely use | Tag |
|---|---|---|---|
| 11 / 12 | (−25, −25) / (25, 25), facing each other, 70 apart | the closest face-off pair: two-man animations | SNAPSHOT 1; F02 |
| **24 → 28** | a half circle at radius 190 (the ropes), each facing the next | **a ready-made walk path** (waypoint walk 24 → 28) | SNAPSHOT 1; F06 |
| 29–32 | x −150, −50, 50, 150 at z 190, facing the centre | a line-up of four | SNAPSHOT 1; F07 |
| 82 / 83 | (−180, 180) / (180, −180), facing out | opposite corners | SNAPSHOT 1; F07 |
| 80, 81, 84–97 | in and around the ring (80 is outside the ropes at (180, −250); several duplicate other positions with another facing) | alternative facings | SNAPSHOT 1 |
| 13–23 | x 0, z 2000, facing the ring; 13 and 16 at y 180, 14 at y 162, the rest y 0 | far end of the arena, or parking places for unused actors | SNAPSHOT 1; F07 (13, 15) |
| **98** | (0, 1000, −5000) | **likely a hiding place**: instant removal of an actor | SNAPSHOT 1; F07 |
| 41, 43 | locker room area | spare locker-room marks | SNAPSHOT 1 |
| 61 | hall (0, 0, 50) | spare hall mark | SNAPSHOT 1 |

Parking marks 70–73 zig-zag between doors, so the Phase 2 waypoint test L10 (70 → 73) was a poor path. F06 uses
24 → 28 instead.

## 7. Stage lookup and victory table

* **Stage lookup** (`0x80125870`):

  | Scene index | Stage |
  |---|---|
  | 1–5 (backstage) | 20, 24, 23, 21, 22 |
  | 6–15 (stage sets of venues 0–9) | 10–19 |
  | 16–25 (rings of venues 0–9) | 0–9 |

  This confirms that raw places 9–15 are the **stage sets of venues 3–9** (King of the Ring … Armageddon). The
  rings of other venues (16–25) are in the table but **no place command reaches them**. **[SNAPSHOT 1]**
* **Victory scenes** (`0x80125988`): The Rock `0x2032` (song 59), Steve Austin `0x2036` (58), Kane `0x2044` (23),
  Rikishi / Grand Master Sexay / Scotty Too Hotty `0x204A` (song 0). Six entries, as Phase 1 said. **[SNAPSHOT 1]**

## 8. What changed in the plan

**New capabilities to check:**

* Stunner and strike-reversal pairs (32 + 33, 31 + 36).
* Walk types 34 and 40.
* The ring path 24 → 28.
* The ring entrance (ID 1).
* Hiding mark 98.
* 37 new camera moves.

**Phase 1 statements corrected:**

* ANIMATION_REFERENCE §7 "two-man moves NOT SUPPORTED". The engine still has no contact code in scenes, but two
  stock IDs play a finisher's two halves, so alignment by marks may be enough: **REQUIRES IN-GAME TEST**.
* §4 H1 is refuted.
* Facing units are now known.

**Tests retired as redundant.** The snapshot answers them, or the production stories already prove them:

* the per-character catalogues (A10–A19, A30–A39);
* the laugh stories A02 and A03;
* the glide-wait stories (T-CAM-05);
* the documented-shot stories C01–C14;
* the spot stories L01–L07;
* objects L13;
* the old waypoint L10;
* the high-risk hall effects X11–X13;
* a second snapshot.

TEST_PLAN §9 has the new order. The tests left are in the **Follow-up Lab** (`phase2/labs/followup`, LAB F01–F10)
and five optional experimental stories.

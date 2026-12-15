# Animation Reference

Scene animations in Ultimate No Mercy 0.87.0: how an animation ID becomes a played animation, every ID the
repository names, the taunt redirection, movement, and the **laugh / Vince McMahon** report.
Tags: see [README.md](README.md#classification-legend).

> **Update after snapshot 1 (2026-12-15):** the 61 table values were read from the running game
> ([SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md) §2–§3).
> * Only IDs 18–21 and 24 are relative. Every other ID plays one file for everybody.
> * `laugh` (14) is the match's "dazed after a move" animation, which explains the Vince McMahon report.
> * IDs 32 + 33 are the Stone Cold Stunner pair, and 31 + 36 a strike-reversal pair.
> * IDs 34 and 40 are two more walks. ID 1 is a ring entrance. IDs 25 and 54 just stand, and 42 = 2.
>
> The sections below are corrected where the snapshot settles them.

## 1. Pipeline: from a scene ID to an animation file

```
JSON "do": "laugh"  ──compiler──▶  0x2A command, byte 3 = 14
   │
   ▼  run_scene_commands (lifted.cpp:134963-134978)
scene_actor_animations[a] = 14
   │
   ▼  show_scene_cast, every frame (lifted.cpp:136449-136504)
entry = 0x8012588C + 14 × 4        ← ovl_b ROM table, 61 entries (IDs 0..60)
   value = u16 at +0  → scene_cast_values[a]  (0x80104CD8)
   flags = u16 at +2  → (flags & 0x1F) × 8 OR'd into the actor's costume / flag word, when flags & 0x3F
   │
   ▼  update_entrance_actor, actor mode -14 (lifted.cpp:142998-143025)
value 0          → animation -5 (a stance / idle animation)
value 1..        → the actor's wanted animation = (s16) value   (0xFFFB = -5: the stance too; snapshot 1)
   │
   ▼  actor_animation_file(record, value) (N64 0x800E609C, lifted.cpp:74332-74395)
1 .. 0x123 (291)   → THE ACTOR'S OWN TABLE: u16 at record + 4 + value × 2
                     (0 there → stance animation -1)
0x2DD9 .. 0x4C02   → that animation file itself (shared by everybody)
anything else      → file 0x2DDE (fallback)
-1 .. -6           → stance tables chosen by the actor's flags (0x10, 0x20, 0x40, 0x80, 0x100, 0x200)
-8, -9             → special cases (next animation, after-end pose)
```

**[SOURCE VERIFIED]** for every step. The 61 `{value, flags}` pairs themselves are ROM data and are **not in the
repository**. They were read from the running game by snapshot 1 (SNAPSHOT_1_FINDINGS.md §2). **[SNAPSHOT 1]**

### 1.1 Why this matters

An ID's value is either **relative** (1–291: an index into the character's own animation table) or **absolute**
(`0x2DD9`–`0x4C02`: one file for everyone). A relative ID plays **whatever that character's table holds at that
index**, and non-wrestler characters (managers, authority figures) can hold very different animations there.
**[SOURCE VERIFIED]**

The mod proves relative values are used on purpose: for custom stories it rewrites entries 18, 19, 20, 21 and 24 to
values 227, 228, 229, 230 and 235, "his four standing taunts" and "his winner's taunt" from each actor's own table
(`mod/src/story.c:306-309`, `358-360`; restored on stop `416`). **[SOURCE VERIFIED]** That this plays each man's
own taunts is **[DOCUMENTED]** as proved (`STORY_UPGRADE_REPORT.md`, `mod/gen/storyc.py:73-75`).

### 1.2 Animation flags (u16 at +2)

| Bits | Meaning | Source | Tag |
|---|---|---|---|
| 0–4 | **The object held while this animation plays.** × 8 → bits 3–7 of the actor's item word; story-scene actors show match object kind `(bits 3–7) − 1` in their hands (0 = nothing; 31 = the actor's own weapon from his looks, via table `0x800F6330`). This is the likely source of the microphone in `mic`, `interview` and `hold out mic`. | `lifted.cpp:136486-136489`; `update_story_scene_actor` `177663`, `177756-177764`; field `item_flags` `7802-7803` | SOURCE VERIFIED (which stock IDs hold what: REQUIRES IN-GAME TEST) |
| 5 | Part of the `& 0x3F` test, not applied | `lifted.cpp:136487` | SOURCE VERIFIED |
| 8 (`0x100`) | Entrance in the **ring** set (venue + 0x10) | `lifted.cpp:134696` header | SOURCE VERIFIED |
| 9 (`0x200`) | Part of the entrance mask `0x700`; its own meaning not established | `lifted.cpp:134982` | UNKNOWN |
| 10 (`0x400`) | **Tag** entrance: two actors (A and A + 1) | `lifted.cpp:134696` header | SOURCE VERIFIED |
| 11 (`0x800`) | Walk: the actor moves from his mark to the next mark(s) | `lifted.cpp:134987-135013` | SOURCE VERIFIED |
| 12–13 | Index of the camera height offset (`0x80125980`, 4 × s16) | `lifted.cpp:136358-136364` | SOURCE VERIFIED |
| 15 (`0x8000`) | Camera look point: set = the match wrestler's position (+50), clear = the scene actor's (+140) | `lifted.cpp:136415-136417`, `74285` | SOURCE VERIFIED |

## 2. Named animation IDs

Names come from the compilers (`mod/gen/storyc.py:69-75`, `arcade_stories.cpp:101-108`, byte-identical). The
original developer took them from the rig's observations in `data\storyscenes\SCENES.md`, which is **not in the
repository**. So the names are **[DOCUMENTED]**, not source-verified. The authoring guide's descriptions are in
`mod/stories/README.md:282-300`.

| ID | JSON name(s) | Guide description | Special handling | Tag |
|---|---|---|---|---|
| 0 | `entrance` | his entrance (stage) | Flags `& 0x700`: starts the entrance sequence (`start_scene_entrance`). Compiler: stage only, wait 0xFF, actor leaves the screen | DOCUMENTED (entrance path SOURCE VERIFIED) |
| 2 | `stand` | standing (default) | Compiler resets the previous speaker to 2 | DOCUMENTED |
| 3 | `mic` | talking into a microphone | Compiler's default talk in stage/ring | DOCUMENTED |
| 4 | `talk` | talking, with gestures | Compiler's default talk backstage | DOCUMENTED |
| 5 | `shout` | leans in, shouting | | DOCUMENTED |
| 6 | `point` | points | | DOCUMENTED |
| 7 | `interview` | holding a microphone up to talk | | DOCUMENTED |
| 8 | `shrug` | arms out: "what?" | | DOCUMENTED |
| 9 | `rub face` | a hand to his face | | DOCUMENTED |
| 10 | `walk` | in through a door | Flag `0x800`: walk mark → mark + 1. Compiler default wait 60 | DOCUMENTED (walk SOURCE VERIFIED) |
| 11 | `turn away` | turns his back | | DOCUMENTED |
| 13 | `drink` | drinks | | DOCUMENTED |
| 14 | `laugh` | laughs | **Wrong name:** file `0x313B`, the match's "dazed after a move" animation, the same on everyone (§4) | SNAPSHOT 1 + SOURCE VERIFIED (look: F01) |
| 15 | `punch` | throws a punch | | DOCUMENTED |
| 16 | `fist up` | raises a fist | | DOCUMENTED |
| 17 | `arms up` | both arms up (celebrating) | | DOCUMENTED |
| 18 | `taunt`, `taunt 1` | his own taunts | Rewritten to own-table entry 227 | SOURCE VERIFIED (redirect) / DOCUMENTED (result) |
| 19 | `taunt 2` | | → 228 | same |
| 20 | `taunt 3` | | → 229 | same |
| 21 | `taunt 4` | | → 230 | same |
| 22 | `run` | in through a door | Flag `0x800` (walk) | DOCUMENTED |
| 23 | `hurt` | doubled over | | DOCUMENTED |
| 24 | `win taunt` | his winner's taunt | → 235 | SOURCE VERIFIED (redirect) / DOCUMENTED (result) |
| 26 | `tag entrance` | two men's entrance (stage) | Flags `& 0x700` with `0x400`: actors A and A + 1 | DOCUMENTED (path SOURCE VERIFIED) |
| 27 | `hold out mic` | holds the microphone out to someone | | DOCUMENTED |
| 28 | `swing` | a big swing | | DOCUMENTED |
| 29 | `fall` | falls down | | DOCUMENTED |
| 30 | `down` | lying down | | DOCUMENTED |
| 33 | `get up` | gets up | File `0x37EF`, the **receiver of the Stone Cold Stunner** (`native_test/tools/export.py:20`): the name is probably misleading | SNAPSHOT 1 (look: F02) |
| 41 | `bring it` | arms out: "come on" | | DOCUMENTED |

The compiler waits 120 frames by default after a taunt (`storyc.py:460`).

## 3. Unnamed IDs

These IDs are accepted as numbers (`"do": 37`; `storyc.py:530-533` allows 0–60) but have no name and no
description in the repository:

**1, 12, 25, 31, 32, 34, 35, 36, 37, 38, 39, 40, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58,
59, 60** (31 IDs).

**Snapshot 1 settles 10 of them** (SNAPSHOT_1_FINDINGS.md §2): 1 = ring entrance; 25, 54 = stance (stand); 42 = 2
(stand); 31 / 36 = strike reversal; 32 = Stunner (with 33); 34, 40 = walks. The other 21 (12, 35, 37–39, 43–53,
55–60) play one file for everybody; their look is catalogued on one Superstar by LAB F03–F05.
**[SNAPSHOT 1]; look REQUIRES IN-GAME TEST**

*(Phase 1 text, superseded by snapshot 1 on the per-character point:)*

They are the most likely place to find handshakes, sitting, clapping, arguing, celebrations and other
interview animations the game's own seven stories use. They must be catalogued **per character type** (a wrestler,
a non-wrestler, a woman), because relative values change by character (TEST_PLAN T-ANI-02). Using a
number in the range 0–60 is within what the compiler already accepts. It is not opcode brute-forcing.

IDs 61–255 are **not safe**: they read past the table (RAW_COMMAND_REFERENCE §5.2).

## 4. The laugh / Vince McMahon report

> **Resolved by snapshot 1 (visual confirmation pending, LAB F01).**
> * Entry 14 holds `0x313B`, an absolute file, so H1 is refuted.
> * File `0x313B` is `wrestler_state_46_dazed_after_move`'s animation (`lifted.cpp:77029`, `77132-77141`), with
>   the low-camera flag `0x8000`. So H2 holds: every Superstar sinks or staggers.
> * `laugh` is a misleading alias. Do not use it. Rename it in Phase 3 (SNAPSHOT_1_FINDINGS.md §3).

**Report (NMU in-game tests):** `"do": "laugh"` makes Vince McMahon look as if he collapses rather than laughs.

**What the source establishes:**

1. `laugh` is ID 14 in both compilers (`storyc.py:70`, `arcade_stories.cpp:103`). No code treats 14 specially.
   **[SOURCE VERIFIED]**
2. The animation played is `value` from entry 14 of `0x8012588C`, resolved by `actor_animation_file`. If `value` is
   1–291 it is **an index into the actor's own table**, and characters can differ. **[SOURCE VERIFIED]**
3. The repository's test stories use `laugh` only on wrestlers (Hollywood Hogan, Scott Hall, the player:
   `qa/stories_test/000_wwf_vs_wcw_invasion.json:64,208,241`; "heel" in `mod/stories/README.md:234`). They do cast
   Vince McMahon (`vince_mcmahon`, ID `0x0901`, `mod/stories/_voices.json:190`) as "boss" in four QA stories
   (`000_wwf_vs_wcw_invasion.json`, `003_scene_interview.json`, `006_tron_table.json`, `014_tron_arenas.json`), but
   only with `mic`, `shout`, `point`, `rub face` and `arms up`, **never `laugh`**. So the repository has no
   evidence either way for laugh on Vince. **[SOURCE VERIFIED]**

**Candidate explanations, from most to least likely:**

| # | Hypothesis | How to tell | Tag |
|---|---|---|---|
| H1 | Entry 14's value is **relative**. Vince's own table holds a different animation (for example a stagger or fall) at that index. | Dump entry 14; dump Vince's table at that index; play ID 14 on Vince and on two wrestlers side by side | REQUIRES IN-GAME TEST |
| H2 | The value is absolute and the animation is a **bent-over laugh** that reads as a collapse on Vince's body and costume | Same side-by-side; if every character bends over the same way, this is it | REQUIRES IN-GAME TEST |
| H3 | Vince's record uses a **different stance table** (flags `0x10`–`0x200`), and the animation ends in a stance (the value 0 / table-0 path, §1) that looks like falling | Check his record's flags +0 during the scene | REQUIRES IN-GAME TEST |
| H4 | The NMU story used a raw number or another alias, not `laugh` | Read the story JSON that showed the problem | UNKNOWN |

**Recommended handling until settled:** do not use `laugh` on non-wrestler characters. Treat **every** relative
animation as character-dependent. TEST_PLAN T-ANI-03 settles this in one session.

## 5. Misleading or risky aliases

| Alias | Issue | Tag |
|---|---|---|
| `laugh` (14) | The "dazed after a move" animation, on everyone (§4) | SNAPSHOT 1 + SOURCE VERIFIED |
| `taunt`… `win taunt` (18–21, 24) | **Not** the original game's animations 18–21 and 24. While a custom story runs, story.c **overwrites** those five table entries. The original meaning of 18–21 and 24 cannot be used in a custom story. | SOURCE VERIFIED |
| `taunt` on a non-wrestler | Entries 227–230 / 235 of a non-wrestler's table may be empty (→ stance) or not taunts | REQUIRES IN-GAME TEST |
| `entrance`, `tag entrance` (0, 26) | Not animations: they start an **entrance sequence** (music, video, the entrance set). They only work on the stage (compiler check, `storyc.py:452`). | SOURCE VERIFIED |
| `walk`, `run` (10, 22) | Movement modes, not poses. They move the actor from mark M to M + 1 (or further, §5.2). | SOURCE VERIFIED |
| `mic` vs `talk` | The compiler picks `mic` in stage and ring, `talk` backstage, when the step has no `do` (`storyc.py:311`). A `mic` backstage may show a microphone where none belongs. | SOURCE VERIFIED (look: REQUIRES IN-GAME TEST) |
| `fall`, `down`, `hurt`, `get up` | All absolute (one file for everyone). `get up` (33) is the Stunner's receiver | SNAPSHOT 1 |
| `interview` vs `hold out mic` | Two-person interview poses, but nothing aligns the two actors except marks | SOURCE VERIFIED (no sync code) |

## 6. Wrestler-specific taunts and victory animations

* **Taunts in scenes:** yes, by the redirection in §1.1. Entries 227–230 are the four standing taunts, 235 the
  winner's taunt. **[SOURCE VERIFIED] redirect, [DOCUMENTED] result.**
* **Other own-table entries** (1–291) can be reached the same way: a future mod change could redirect a *free* scene
  ID (one of the unnamed ones, §3) to any own-table index, as story.c does for taunts. This is a **mod change**, not
  an engine change. **[SOURCE VERIFIED] mechanism.**
* **Victory animations:** the engine's own victory scene (sequence `0x2D`) plays after ordinary matches for six
  Superstars listed in the table at `0x80125988` (6 bytes each: Superstar, scene, song; `pick_victory_scene`,
  `lifted.cpp:134246-134253`). Story scenes do not use it. **[SOURCE VERIFIED]**

## 7. Moves and finishers in a cutscene

| Question | Answer | Tag |
|---|---|---|
| Can a scene play a finisher's attacker animation? | Only if a scene ID's value points at that move's own-table index. No stock ID is known to. A redirect like the taunt one would do it for the attacker. | SOURCE VERIFIED (mechanism) / REQUIRES IN-GAME TEST |
| Can it play a two-man move (grapple, slam, finisher) with a victim? | No contact or pairing code runs in scenes. **But** stock IDs 32 + 33 are the two halves of the Stone Cold Stunner, and 31 + 36 a strike reversal (snapshot 1). Started in the same frame on facing marks (11 / 12), they may line up | SOURCE VERIFIED (no pairing code) / REQUIRES IN-GAME TEST (LAB F02) |
| Can a scene start a real match moment? | No scene op starts gameplay. Mid-match triggers (`"script"`) work inside matches, not in scenes. | NOT SUPPORTED |

## 8. Movement, walking, running, turning and orientation

| Topic | Engine behaviour | Tag |
|---|---|---|
| Placing | `0x2A` puts the actor on a mark: x, y, z and **facing** come from the mark (`put_scene_slot_on_mark`, `lifted.cpp:134375-134389`; 8 bytes: s16 x, y, z, u16 facing) | SOURCE VERIFIED |
| Teleport | A new `0x2A` with another mark moves the actor at once | SOURCE VERIFIED |
| Walk / run | Mark M to M + 1; the actor's target slot is `a + 4`. Four IDs carry the walk flag: 10, 22, **34, 40** (snapshot 1) | SOURCE VERIFIED (34 / 40 look: F06) |
| Multi-point walk | Two consecutive `0x2A` with the same byte 0 and animation walk M → M + 1 → … → final (RAW_COMMAND_REFERENCE §5.1) | SOURCE VERIFIED (path: REQUIRES IN-GAME TEST) |
| Walk anywhere | Only to the next mark(s) in table order. There is no free destination. | NOT SUPPORTED |
| Turning on the spot | No turn op. Facing comes from the mark. `turn away` (11) is an animation. A different facing needs a different mark. | NOT SUPPORTED (as a command) |
| Facing units | u16, **4096 per turn** (all stock marks are multiples of 512 = 45°); direction `(x, z) = (sin, cos)` | SNAPSHOT 1 (inferred from the 99 marks) |
| Walk speed | The animation's own. No speed parameter. | NOT SUPPORTED |
| Door walks | Hall doors at marks 55, 57; parking lot 70, 72, 74 (the third walks out) (`storyc.py:66`) | DOCUMENTED |

## 9. Open questions

| # | Question | Test | Status after snapshot 1 |
|---|---|---|---|
| A1 | The 61 `{value, flags}` pairs at `0x8012588C` | T-ANI-01 | **Answered** (SNAPSHOT_1_FINDINGS §2) |
| A2 | What IDs 1, 12, 25, 31, 32, 34–40, 42–60 show, per character type | T-ANI-02 | 10 settled by data; 21 looks left, one Superstar suffices: **LAB F03–F05** |
| A3 | Why `laugh` looks like a collapse on Vince McMahon | T-ANI-03 | **Explained** (dazed file `0x313B`); visual: **LAB F01** |
| A4 | Which stock IDs hold an object (flag bits 0–4), and which object kinds exist (microphone, chair, …) | T-ANI-01 + T-INT-03 | Stock: 3, 6, 7, 27 (kind 7, the microphone) and 13 (kind 28). Other kinds: an add-on change (roadmap priority 7) |
| A5 | Whether `fall` / `down` / `hurt` differ by character | T-ANI-02 | **No**: absolute files |
| A6 | Do the Stunner (32 + 33) and reversal (31 + 36) pairs line up on marks 11 / 12? | T-INT-04 | **LAB F02** |

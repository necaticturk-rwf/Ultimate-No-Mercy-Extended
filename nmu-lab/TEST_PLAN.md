# Test Plan (Phase 2 in-game verification)

Every open question in the Phase 1 references, as a concrete test. **None of these tests has been run.** They
need Windows, a lawful No Mercy ROM and an Ultimate No Mercy 0.87.0 build (or the QA harness).

Tags: see [README.md](README.md#classification-legend).

## 0. General rules

1. **Dump before you sweep.** Most unknowns are ROM tables (animations, marks, camera moves, stage lookup). Read them
   from a RAM snapshot first; test visually only what the dump shows exists. No opcode is brute-forced; the only
   number ranges tested are the ones the compiler already accepts (animations 0–60, marks 0–98, places 1–8) plus
   places 9–15, which the source shows to be plain scene indices.
2. **RAM snapshots without code changes.** A run with `WCW_QUIT_AFTER=<seconds>` and `WCW_QA_STATE=<x.csv>` set
   writes the game's memory to `<x>.rdram.bin` just before it closes itself
   (`exe/WWFNoMercyRecomp/src/main/main.cpp:1531-1560`, `crash_report.cpp:466-468`; `qa.ps1:181`): 8 MB of N64 RAM,
   then 48 MB of the mods' memory. End the run **during** a story scene, so ovl_b's tables are resident and story.c's
   taunt redirect is active. The RAM is stored as 32-bit words in the PC's (little-endian) byte order: the byte at
   N64 address A is at file offset `(A − 0x80000000) XOR 3` (as `qa/pages_dump.py` reads it); a 16- or 32-bit value
   is then put together big-endian from those bytes. **[SOURCE VERIFIED]** (snapshot facility)
   *Erratum (Phase 2): the Phase 1 text said the file was simply big-endian; it is not. Phase 2's
   `1 - Take a snapshot.bat` and `nmu_extract.exe` implement this rule; see `phase2/README.md`.*
3. **Record everything** at 60 fps with the game's own frame counter visible if possible; note game version,
   build, ROM, story file and step.
4. **Back up the save** before any test that uses raw `0x80`, `0x90` or `0xA0` (they change story save data).
5. **Raw commands** go in `{ "raw": "XXXXXXXX" }` steps. Keep the actor nibble 0–3, animations 0–60, marks 0–98.
6. Put test stories in `qa/stories_test/` style files, named `nmu_*.json` (outside the shipped `mod/stories/`).
7. Each result goes back into the reference document as a new tag (DOCUMENTED → verified in-game, with the date and
   recording).

## 1. Priority 0 — table dumps (one session, no visuals needed)

| ID | Question | Procedure | Read from the snapshot | Settles |
|---|---|---|---|---|
| **T-ANI-01** | The 61 scene animation entries | Run a story scene, stop the QA run inside it | `0x8012588C`, 61 × 4 bytes (u16 value, u16 flags). Entries 18–21 and 24 show the redirect (227–230, 235). Run a second time **outside** a custom story (the game's own Story Mode scene) for the originals of 18–21 and 24. | ANIMATION A1, A4 |
| **T-CAM-01** | The scene camera move table | Same snapshot | Pointer at `0x80104470` (should be `0x80124148`); 8-byte entries until a 0 word: path pointer, from page, to page; for each, the six paths' point counts and values (4 bytes a point) | CAMERA C1, C2 |
| **T-LOC-01** | Marks, stage lookup | Same snapshot | Marks `0x801259AC`, 99 × 8 (s16 x, y, z, u16 facing); `scene_stage_by_scene` `0x80125870`, 28 bytes | LOCATION L1, L2, L4, L5 |
| T-ANI-01b | Vince McMahon's own animation table | A scene with Vince on screen | His scene actor record (`*0x80106128` + actor × `0x318`): the u16 at `+4 + 14 × 2`, and at `+4 + 227 × 2` … `235 × 2` | ANIMATION A3 (H1) |
| T-VIC-01 | Victory-scene table | Any snapshot with ovl_b resident | `0x80125988`, 6 × 6 bytes (Superstar, scene, song) | DIRECTOR Path 2 |

Expected from source: every table at the addresses in `exe/WWFNoMercyRecomp/src/game/lifted.cpp:12075-12095`.

## 2. Priority 1 — the reported problem and the animation catalogue

| ID | Question | Procedure | Expected (from source) | Record |
|---|---|---|---|---|
| **T-ANI-03** | Why `laugh` looks like a collapse on Vince McMahon | One hall scene, spots 1 and 2: Vince and Steve Austin, both `"do": "laugh"` (ID 14), `"wait": true`. Repeat with Vince and The Rock; repeat in the ring. Then Vince with `"do": 14` to rule out H4. | If entry 14's value (T-ANI-01) is 1–291: different animations on Vince and Austin (H1). If ≥ `0x2DD9`: the same animation on both (H2). | Side-by-side video; the values from T-ANI-01b |
| **T-ANI-02** | What every ID 0–60 looks like, per character type | Generate test stories: one scene per 10 IDs, a bubble "ID nn" before each, three runs: a wrestler (Steve Austin), a non-wrestler (Vince McMahon), a woman (for example Chyna). IDs 0 and 26 are entrances: stage only. IDs 10 and 22 are walks: give them a door mark. | Relative IDs differ by character; absolute IDs do not. Flag bits 0–4 show an object in the hands. | Video; a table ID → name → relative/absolute → object → notes |
| T-ANI-04 | Taunts on non-wrestlers | `"do": "taunt"` … `"win taunt"` on Vince McMahon and on a manager | Own-table entries 227–230 / 235; empty → a stance | Video |

## 3. Priority 2 — camera

| ID | Question | Procedure | Expected | Record |
|---|---|---|---|---|
| T-CAM-02 | Each known shot's position | For each place, cut to every known shot (CAMERA §3) with mask 0 (`raw` `60 00 00SS`), hold 60 frames; stop a QA run on each to read `0x80104540` (x, y, z, angles) | A fixed framing per shot | Screenshot + six values per shot |
| T-CAM-03 | Tracking vs locked | Same shot with mask 0 and with the actors' mask; a speaker walking | Mask 0: no re-aim; mask ≠ 0: blends toward actors over up to 256 frames | Video |
| T-CAM-04 | F6 free camera in a scene | During a bubble, press F6, move, press F6 again | Unknown: the look-at override once gave a black picture in scenes (`mod/NOTES.md:2315`) | Video; whether the bubble stays |
| T-CAM-05 | Glide and wait | `raw` `60 FF 00SS` on a shot T-CAM-01 shows as a spline move | The next command starts when the glide ends; A skips | Video |
| T-CAM-06 | Unknown shot IDs found by the dump | Only IDs T-CAM-01 lists with from or to = `0x37` | A framing per ID | Screenshot table |

## 4. Priority 3 — locations, interactions, effects

| ID | Question | Procedure | Expected | Record |
|---|---|---|---|---|
| T-LOC-02 | Raw places 9–15 | A story in a ring venue; scene: `raw` `19000002` (then `1A` … `1F` in separate runs), cast on marks 33 and 34 by actor commands, camera shot 74 by `raw` | The stage set of venue P − 6 | Screenshot per P |
| T-LOC-03 | Unattributed marks | Only after T-LOC-01: put an actor on each unattributed mark whose coordinates fall inside a set's bounds | He stands in that set | Screenshot table |
| T-INT-01 | Punch reach between spots 1 and 2 | Each place: `punch` on spot 1, `hurt` then `fall` on spot 2, waits 0 and 12 frames | Contact depends on mark distance | Video |
| T-INT-02 | A belt carried in a scene | Needs a pack whose scene cast part has `+0xA = belt + 1`: hex-edit a compiled pack (scene cast parts are 12 bytes: five u16 codes, then the u16 at +0xA), or wait for a Phase 2 compiler option | `set_belt_carrier` → belt model on the actor | Video per pose |
| T-INT-03 | Objects in hands | Play `mic`, `interview`, `hold out mic` in the hall and in the ring; compare with T-ANI-01 flag bits 0–4 | Object kind = bits − 1 | Screenshots |
| T-WLK-01 | Waypoint walk | Parking lot: `raw` `20 FF 460A` then `20 00 490A` (actor 0, marks 70 → 73; erratum: Phase 1 wrote `2A`, see RAW_COMMAND_REFERENCE §1, Notation) | Walk 70 → 71 → 72 → 73 | Video |
| T-FX-01 | Effects 5, 6, 9, 10 | Each effect with `wait` 240 on the stage, in the ring and in the hall | Pyro / light cues on stage; unknown backstage; effect 9: song 0x3E after 40 frames | Video with sound |
| T-FX-02 | Place transitions 0–3 | Hall → locker room with `"fade": 0`, `1`, `2`, `3` | Different fade directions / speeds | Video |
| T-FX-03 | Songs and sounds | Effects 0, 1, 2, 4, 9; `"wait"` backstage | Identify sounds `0x15`, `0x49`, `0x4A`, crowd cue `0x4F`, songs `0x37`, `0x3E` | Audio clips |
| T-TXT-01 | Auto-advancing bubble | Compile a story, list its string IDs (`0xE000` + n in compile order, `storyc.py`), then `raw` `30 B4 E0nn` | The bubble closes after 180 frames without A | Video |

## 5. Priority 4 — limits and Director Mode paths

| ID | Question | Procedure | Expected | Record |
|---|---|---|---|---|
| T-LIM-01 | Command limit | Stories with 2,000 and 2,100 commands (generated waits) | 2,000 plays; above 2,048 the story does not start (`story.c:475`) | Result + log |
| T-LIM-02 | Long scene | One scene of 30 minutes of chained waits | No cap expected | Result |
| T-DIR-01 | Throw-away match | Node with `{ "when": "time 0:01", "do": "end", … }` | Match ends at once; entrances still play | Video, timings |
| T-DIR-02 | Victory scene | Win an exhibition match with a Superstar from the T-VIC-01 table | The game's own victory scene plays | Video |

## 6. Order of work

1. T-ANI-01, T-CAM-01, T-LOC-01, T-ANI-01b, T-VIC-01 (one QA session, snapshots only).
2. T-ANI-03 (the reported bug), then T-ANI-02.
3. T-CAM-02 … T-CAM-06.
4. The rest by production need.

## 7. Risks during testing

| Risk | Mitigation |
|---|---|
| A raw command corrupts scene state | Stay inside the ranges in rule 5; never use actor nibbles 4–15 |
| A story changes save data | Back up the save; avoid `0x80` / `0x90` / `0xA0` except in a dedicated test |
| The unexplained 2026-11-01 bubble freeze | Note any freeze with its crash report (`qa\game\crash_reports\`) |
| Misreading relative animations | Always test on at least three character types (after snapshot 1: only IDs 18–21 and 24 are relative; one Superstar is enough for the rest) |

## 8. Phase 2 lab coverage

Phase 2 (`phase2/`, branch `nmu/cutscene-lab-phase2`) turns this plan into ready-to-run test stories and a
snapshot tool. Each test step in a lab story has a code (for example `C01-03`) that is shown on screen and has a
row in the results forms (`phase2/labs/results/`). The table lists which lab stories carry each test of this
plan; the codes per story are in `phase2/labs/manifest.json`. All of it is **statically validated only**: no
lab result exists until the tests are run in the game.

| Test | Lab stories (number of test codes) | Note |
|---|---|---|
| T-ANI-01 | 00 (1) | `1 - Take a snapshot.bat` + `nmu_extract.exe`, report sections 1 and 0 |
| T-ANI-01b | 00 (1) | report section 6 (own tables of all four scene actors, entry 14 side by side) |
| T-CAM-01 | 00 (1) | report section 2 |
| T-LOC-01 | 00, A18, A28, A38, L01–L09, L14 (74) | report sections 3 (numbers) and the spot stories (looks) |
| T-VIC-01 | 00 (1) | report section 5 |
| T-ANI-03 | A01–A03 (19) | the laugh: hall, ring, the McMahons |
| T-ANI-02 | A10–A39 (198) | IDs 0–60 on Vince McMahon (A10–A19), Steve Austin (A20–A29), Chyna (A30–A39) |
| T-ANI-04 | A12, A22, A32 (15) | IDs 18–21, 24 on each of the three |
| T-CAM-02 | C01, C03, C05, C07, C09, C11, C13, X01–X07 (65) | locked shots (raw `6000SSSS`); X01–X07 use the stage shots after a raw place |
| T-CAM-03 | C01, C03, C05, C07, C09, C11, C13 (44) | tracking (the compiler's camera step) |
| T-CAM-04 | C15 (6) | F6 during a bubble, a hold, a cut; ring and hall |
| T-CAM-05 | C02, C04, C06, C08, C10, C12, C14 (44) | glide waits (raw `60FFSSSS`) |
| T-CAM-06 | F08–F10 (39) | Added after snapshot 1 (§9): only the 37 page-`0x37` moves the T-CAM-01 report lists outside the 44 documented ones |
| T-LOC-02 | X01–X07 (28) | raw places 9–15, one story each |
| T-LOC-03 | F07 (6) | Added after snapshot 1 (§9): the useful unattributed marks (F02 also uses 11 / 12, F06 the path 24 → 28) |
| T-INT-01 | L11–L12 (16) | hall and ring, same frame and 12-frame delay |
| T-INT-02 | — | Not in Phase 2. Needs a hex-edited compiled pack or a compiler change; both are outside Phase 2's "no engine change" scope. |
| T-INT-03 | L13 (10) |  |
| T-WLK-01 | L10 (3) | raw `20FF460A` + `2000490A`, then the run version |
| T-FX-01 | X08–X13 (10) | X11–X13 (hall) are high risk: last |
| T-FX-02 | X08, X14 (5) |  |
| T-FX-03 | X08 (6) |  |
| T-TXT-01 | X15 (1) | raw `30B4TTTT`, TTTT = the compiler's own text ID |
| T-LIM-01 | — | Not in Phase 2. Not needed for the Phase 2 labs (the largest lab story compiles to under 2.4 KB). Phase 3. |
| T-LIM-02 | — | Not in Phase 2. As T-LIM-01. Phase 3. |
| T-DIR-01 | A01 (1) | every lab story ends this way; recorded once (A01-08) |
| T-DIR-02 | — | Not in Phase 2. No story needed: win an exhibition match with a Superstar from the T-VIC-01 report. After the snapshot. |

The T-ANI-01 row above also asks for a second snapshot **outside** a custom story (the originals of 18–21 and
24). `1 - Take a snapshot.bat` can do that: start it, then play a scene of the game's own Story Mode instead of
LAB 00 and wait there; the report's section 0 then says "taunt redirect not active". This is optional.

## 9. After snapshot 1: the tests still needed (2026-12-15)

Snapshot 1 ([SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md)) answered every table question.

### 9.0 Revised for NMU's directing priorities (2026-12-15)

**The full recorded Follow-up session is not a prerequisite for priorities 1–5** (positions, facing, camera, camera
moves, paths; RESEARCH_REPORT §7.3):

* **Positions and facing.** The mark-to-slot mechanism is SOURCE VERIFIED. Coordinates and facing units come from
  snapshot 1's 99 marks. The add-on writes the characters' place slots and never changes the mark table, so F07 is
  not needed.
* **Camera.** The custom-camera code is production-proven (`story_cam_cut`). The 44 documented shots stay usable, so
  the 37 unused shots (F08–F10) are optional.
* **Paths.** How walks turn, arrive and how fast they move is in the source (`lifted.cpp:177244`). F06 is optional.
* **What is still open** (a raised y, the look of a turn in place, smoothness, whether a new add-on loads beside the
  main mod) is checked by the add-on's own test story, not by the Follow-up Lab.

**Minimum tests, in order:**

| # | When | Test | Time |
|---|---|---|---|
| 1 | **Now: milestone 1.2** (`NMU-Directing-M1.2.zip`, [directing/README.md](directing/README.md) §2). M1 (2026-12-17): hooks never ran. M1.1: hooks ran, shots wrong (lens, x axis) | **T1** the game starts with the add-on; **T2** one of NMU's own stories still plays; **T3** the demo `NMU M1.2 DIRECTING DEMO`: four wrestlers at given XYZ and facings, judged first on the game's own wide shot, then three custom shots (wide, two-shot, close-up) and the game's wide again (codes M1.2-1 … M1.2-5); **T4** optional: the demo without the add-on (its fallback). Send the recording or notes and `NoMercyRecompiled.log`. **It gates every later step.** A raised y (apron, steps, the floor outside the ring) and turns by walking move to step 2's test story | about 10 min |
| 2 | Before roadmap step 3 (priorities 7–8) | **F02** (pairs) and **F03–F05** (names of the 25 unknown animations) | about 15 min |
| 3 | Any time, optional | F01, X15, X14, F06, F08–F10, X01, X09, X10 | |

**Retired by this revision:** F07 (custom positions replace the stock marks).

The table below is the earlier order (before this revision). Its entries now count as row 2 or 3 above.

| # | Story (codes) | Test | Why it matters |
|---|---|---|---|
| 1 | F01 (4) | T-ANI-03, T-DIR-01 | Confirms `laugh` = dazed on everyone; renaming the alias needs a program build (RESEARCH_REPORT §7.1), so documentation value only |
| 2 | F02 (4) | T-INT-04, T-INT-01 | Stunner and strike-reversal pairs, and a close-range punch: proof of concept for synchronized moves (priority 8) |
| 3 | F03, F04, F05 (25) | T-ANI-02 | Names for the 21 unknown animations and the doubtful ones (12, 28–30); one Superstar suffices (priority 8) |
| 4 | F08 (8) | T-CAM-06 | Eight unused ring shots (optional: custom cameras cover framing) |
| 5 | F06 (3) | T-ANI-02, T-WLK-01 | Walk types 34 and 40; the 24 → 28 path along the ropes (optional: priority 5 is tested in the add-on story) |
| 6 | F07 (6) | T-LOC-03 | Retired (see above) |
| 7 | X15 (1) | T-TXT-01 | Self-closing bubbles, for scenes without dialogue (JSON `raw` today) |
| 8 | X14 (4) | T-FX-02 | The four transitions (JSON `"fade"` today) |
| 9 | F09 (16), F10 (15) | T-CAM-06 | The other 29 unused shots (optional) |
| 10 | X01 (4), X09 (3), X10 (3) | T-LOC-02, T-FX-01 | Another venue's stage set as a backdrop; entrance pyro in a scene (priorities 6 and 9) |

**Retired as redundant.** The snapshot answers them, or production stories already exercise the feature:

| Retired | Why |
|---|---|
| A02, A03; A10–A19, A30–A39 (per-character catalogues); A12 / A22 / A32 (taunts) | Every non-taunt ID is the same file on everyone; the laugh is explained; the taunt values per Superstar are in the snapshot |
| A20–A29 (the full Austin catalogue) | Replaced by F03–F05, which hold only the IDs whose look is unknown |
| C01–C14 (documented shots, locked / tracking / glide-wait) | Production uses these shots; the table gives cut or glide and duration; a `wait` of that length replaces the glide-wait (T-CAM-05) |
| L01–L07 (spots), L13 (objects), L10 (zig-zag waypoint), L11 (hall punches) | Coordinates, facing and objects are in the snapshot; F02 and F06 replace L10–L11 |
| X02–X07 (raw places 10–15) | The stage lookup confirms what each shows; X01 proves the mechanism |
| X11–X13 (hall effects) | High crash risk, no use for the roadmap |
| A second snapshot | Not needed |

**Optional, low value:** C15 (F6 free camera), L08 / L09 (door walks: production-proven), L12 (ring sync hits),
L14 (spawn and remove), X08 (sounds), T-DIR-02 (a victory scene after an exhibition win by The Rock, Austin, Kane,
Rikishi, Grand Master Sexay or Scotty Too Hotty: no story needed).

**Deferred to the add-on steps:** T-INT-02 (belts, priority 7), T-LIM-01/02 (limits), the custom camera coordinates
(priority 3, in the add-on test story).

**New test ID:** **T-INT-04**, the two-man stock pairs. Play 32 + 33 and 31 + 36 in the same frame on marks 11 / 12
(and 3 / 4) and record whether they line up.

# Project Status — NMU Cutscene Lab

**As of:** 2026-12-19 (milestones 4.5 and 4.6 approved in the game; next milestone waits for NMU's instructions) \
**Phase:** 2 (Verification Toolkit) — **snapshot 1 done and analysed; roadmap re-ordered to NMU's directing
priorities; next: roadmap step 1 (add-on mod), on NMU's go-ahead** \
**Branches:** `nmu/cutscene-lab-research` (Phase 1, base `e070b87` = upstream v0.87.0 `7d2809d` + importer
research) and `nmu/cutscene-lab-phase2` (Phase 2, based on the Phase 1 branch)

## Phase overview

| Phase | Goal | Status |
|---|---|---|
| 1 — Engine research | Document the cutscene engine from source; classify every finding | **Done**, in review ([PR #1](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/1)) |
| 2 — Verification | Tools and test stories that settle the open questions in the game (TEST_PLAN) | Toolkit done. **Snapshot 1 run by the user (2026-12-15)**: all tables read ([SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md)). Visual tests: **Follow-up Lab, not run yet** |
| Next — add-on steps 1–5 | NMU's priorities 1–9: positions, facing, camera, camera moves, paths (steps 1–2); belts, props, animations, moves (step 3); environments (step 4); audio, lighting, effects (step 5) | **Step 1 built (2026-12-16), tested in the game (2026-12-17): the M1 add-on loaded but its hooks never ran** (hooked functions without a compiled hook place in 0.87.0's converted code; the recording showed only the fallback marks and shots). **M1.1 (2026-12-17)** hooks two compiled places and ships a new demo layout and shots, `NMU-Directing-M1.1.zip` ([directing/README.md](directing/README.md)). CI: built from source, static checks (now including the compiled-place check) and the .bat test pass. **M1.1 in the game (2026-12-17): the hooks ran, but every custom shot was far too close and on the wrong side** (the scene lens is 33°, 2.5× narrower than planned, and the camera's x mirrors the marks'). **M1.2** (`NMU-Directing-M1.2.zip`) fixes both in the add-on and starts and ends its demo on the game's own wide shot. **M1.2 in the game (2026-12-17): positions, facings and shots much better**; two story-side faults (a silent Vince kept the mic animation; bubbles over faces) fixed in the demo JSON only (M1.2b, same add-on, not yet seen in the game). Final command and framing rules: [directing/NMU_DIRECTING_REFERENCE.md](directing/NMU_DIRECTING_REFERENCE.md) (Turkish). **Step 2 = M2 (2026-12-17):** WALK, TURN, GLIDE, ORBIT, FOLLOW (add-on 0.2.0); **verified in the game (user's report, 2026-12-17)**. **M3 built (2026-12-17):** MUSIC (a wrestler's entrance theme started / faded out at any step, folder themes included), entrance and promo-interruption rules, one non-canon Vince/Austin demo (add-on 0.3.0, `NMU-Directing-M3.zip`); **tested in the game with good results (user's report and audio recording, 2026-12-17)**, the only request being the sound balance. **M3.1 (2026-12-17):** CROWD (one of the game's crowd reactions at a set frame and level) and MIX (the game's song's level and the crowd loop's), and the demo's holds during Austin's music made silent: every `{"wait": n}` plays the crowd reaction 0x4F while it waits, which buried his theme (add-on 0.3.1, `NMU-Directing-M3.1.zip`); **verified in the game (user's report, 2026-12-17)**. Seamless stage→ring walk and a folder theme file's volume: not supported. **Step 3 = M4 (2026-12-17):** ANIM (any of the game's animation files on a wrestler: hold, loop, delay, release), MOVE (two-man moves, receiver aligned by the game's own driver: Stunner demo), BELT (the game's carried belt), no teleport at animation changes, plus a crowd-cue test story (add-on 0.4.0, `NMU-Directing-M4.zip`); **tested in the game (2026-12-18): the commands worked in the recording (belt shown, Stunner aligned with no overlap, holds, get-up); the user's requests were choreography.** **M4 Revision (2026-12-18), no new command, same add-on:** real entrances (the game's own on the stage, then the flat aisle at y 0, a cut to the apron and the game's climb-in file 2122), the attacker's get-up (ANIM −9), the receiver kept down to the end, a corner walk and taunt, silent pauses (`5Bnn0000`, effect 11: no crowd cue), varied crowd cues, the scene clock corrected to 30 frames ≈ 1 s, and the crowd catalogue (16 of cues 69–88 sound; 75, 83, 84, 88 silent; only 79 = boo is certain) (`NMU-Directing-M4R.zip`); **tested in the game (2026-12-18): the entrance, the aisle, the climb-in (2122 ≈ 39 frames), the Stunner and the silent pauses worked; the user's requests:** the belt missing in the entrance, a freeze after the climb and a walk out of frame (demo JSON), Austin's name in a bubble (demo JSON: a directed entrance), Austin left crouching (−9 showed nothing), the taunt played three times (scene animations loop), Rock up during the white fade-out (the add-on held only at scene step 0x2A). **M4 Revision 2 (2026-12-18), add-on 0.5.0, no new command:** BELT also writes the story belt byte the game's entrance reads (restored at the scene's end); the last pose held through the fade-out (step 0x2E); ANIM takes the scene's own animations 1–60 (taunts), play counts (end 2–9 / −1…−9 with an automatic give-back) and a chain (delay −1); demo with both wrestlers on the game's own entrance (its name tag), the climb given back by itself with a FOLLOW, the Stunner + the game's post-move recovery file 2171 chained, one taunt (ANIM 18), Rock down to the end; ready recipes (reference §2.7) (`NMU-Directing-M4R2.zip`); **approved by NMU in the game (2026-12-18)**. **M4.5 (2026-12-18), add-on 0.6.0:** a fifth to eighth wrestler (extra wrestlers 4–7: EXTRA, XWALK; ANIM / MOVE / FOLLOW / MUSIC take 4–7; the 4 limit's sources and the approach: [directing/M45_ACTOR_CAPACITY_REPORT.md](directing/M45_ACTOR_CAPACITY_REPORT.md)), ANIM 1–60 fix, demos A/B/C (`NMU-Directing-M4.5.zip`); CI and simulation only; **FAILED in the game (2026-12-18): all three demos went to a white screen and the game crashed inside the fifth wrestler's one-frame build.** **M4.5 Revision 1 (2026-12-18), add-on 0.6.1, diagnostic build:** the extra built in the front end's own order, one game call a frame after the scene's four are loaded, flushed checkpoints before/after each call, DIAG, ANIM back to 0.5.0, staged tests T0–T5, rollback to M4R2 ([directing/M45R1_ROOT_CAUSE.md](directing/M45R1_ROOT_CAUSE.md), `NMU-Directing-M4.5R1-Diagnostic.zip`); **tested in the game (2026-12-18): T0, T1, T2 passed; T3 crashed inside the fifth wrestler's model-slot build (`build_slot_model(4, 0, 0)`, a write to game address 0, the same path as M4.5); T4/T5 not run.** ([directing/M45R1_ROOT_CAUSE.md §12](directing/M45R1_ROOT_CAUSE.md)). **M4.5 Revision 2 (2026-12-19), add-on 0.6.2, diagnostic build:** the crash-time memory dumps (R1 T3 and M4.5) show the cause: the game's `keep_hand_pictures` (run by the main mod's `skel_textures` inside `build_slot_model`) copies into the slot's hand buffers, which `load_hand_meshes` prepares only for the match's own slots ($gp = 4); slot 4's were empty, so it wrote 0x200 bytes to address 0 (the exact fault address). Not a fundamental engine limit. R2 prepares the extra slot's hand entries and triple pools with the game's own functions before the build (step 1b), checks them before each call that uses them (no call when missing: checkpoint 39) and frees them with the model ([directing/M45R1_ROOT_CAUSE.md §13](directing/M45R1_ROOT_CAUSE.md), `NMU-Directing-M4.5R2-Diagnostic.zip`); **tested in the game (2026-12-19): T0, T3, T4, T5 passed; the build crash did not recur; five wrestlers on screen together. Static five-wrestler scenes: IN-GAME VERIFIED** ([directing/M45R1_ROOT_CAUSE.md §14](directing/M45R1_ROOT_CAUSE.md)). **Dynamic five-wrestler demo (2026-12-19), JSON only, add-on 0.6.2 unchanged, no new package:** `directing/stories/nmu_m45_dx_ambush_dynamic.json` (the D-Generation X ambush: the extra wrestler walks the aisle beside Triple H, climbs in, walks a two-point path in the ring, speaks, gives the Stunner; reference §2.8.11); **ran to the end in the game without a crash (2026-12-19): five wrestlers at once; physical interaction and sound not approved** (an extra's ANIM 1–60 indexes his own move table: the looped "bodyslam"; the crowd loop never starts in a story scene: silence). **M4.5 Revision 3 (2026-12-19), add-on 0.6.3:** CROWD cue 0 starts the arena's crowd loop (the game's own `play_crowd_cue(0)`); the DX demo rewritten as a four-on-one (all four enter, surround, punches with direction-matched hit reactions, Triple H's clothesline, kicks on the mat with lying-hit reactions, taunts; reference §2.8.11), continuous-crowd standard R49–R52 (`NMU-Directing-M4.5R3.zip`); static checks only, **not seen in the game**. The game's stomp on a downed man is move 4510; its file is not known yet. **M4.5 R4/R5 (JSON only): R5 APPROVED by NMU in the game (2026-12-19); M4.5 closed.** **M4.6 (2026-12-19), add-on 0.7.0:** championship title line on the game's own entrance caption (BELT's third value; `NMU-Directing-M4.6.zip`); static checks only, not tested in the game. 6–8 wrestlers not tested; M5 ON HOLD. A ramp/stage walk (no height data in scenes) and a corner climb (the game's slide code does not run in scenes): not supported for now. Belt in the hand / raised, objects, the Chokeslam's files: M4.1. Steps 4–5 not started. Delivered as a separate add-on mod, because the program and the main mod cannot be rebuilt from this repository ([RESEARCH_REPORT.md §7.1](RESEARCH_REPORT.md#71-how-new-features-reach-the-game-finding-2026-12-15)) |

**Objective (clarified 2026-12-15):** extend the existing Story Mode JSON system inside the game. There will be no
standalone studio, editor or separate application. Every change stays backward compatible: existing stories play
exactly as today. **Priorities (NMU, 2026-12-15):** 1 XYZ positions, 2 facing, 3 camera eye and look-at, 4 fixed
cameras and controlled moves, 5 walking paths, 6 environments (Commissioner's Office first), 7 belts and props,
8 animations and synchronized moves, 9 audio, lighting and effects. The roadmap with priorities is in
[RESEARCH_REPORT.md §7](RESEARCH_REPORT.md#7-prioritized-development-roadmap).

## Phase 2 deliverables

| Deliverable (Phase 2 request) | Where | Status |
|---|---|---|
| Task 1: does the shipped exe support the QA snapshot without recompiling? | [phase2/README.md §3](phase2/README.md#3-task-1--runtime-table-extraction) | **Yes** (SOURCE VERIFIED; confirmed on the user's exe by the first run) |
| Task 1: Windows launcher + extraction utility | `phase2/windows/1 - Take a snapshot.bat`, `2 - Read a snapshot.bat`, `phase2/extractor/nmu_extract.c` (static exe, no dependencies) | Done; tested on synthetic data and with a stand-in game |
| Task 1: report of the 61 animations + flags, camera moves + paths, 99 marks + facing, stage lookup, victory table, character-specific entries | report sections 1–6 and nine CSV files | Done (format tested; real values come from the first snapshot) |
| Task 2: Camera Lab, 44 documented shots by place, ring first; locked / tracking / glide; F6 | `phase2/labs/camera/` (C01–C15, 138 test codes) | Done, statically validated |
| Task 3: Animation Lab, IDs 0–60 on Steve Austin, Vince McMahon, Chyna; the laugh problem separately | `phase2/labs/animation/` (A01–A03 laugh, A10–A39 catalogue; 218 codes) | Done, statically validated |
| Task 4: Location and Interaction Lab; experimental raw places 9–15 and effects | `phase2/labs/location/` (L01–L14, 90 codes), `phase2/labs/experimental/` (X01–X15, 49 codes) | Done, statically validated |
| Task 5: Phase 2 branch, ZIP packages, GitHub Actions | `nmu/cutscene-lab-phase2`; `.github/workflows/nmu-cutscene-lab.yml`; pre-release `nmu-cutscene-lab-phase2` | Done |
| Results template | `phase2/labs/results/` (CSV per lab, all-in-one CSV, text sheet) | Done |
| Windows instructions | `phase2/windows/START HERE.txt`, `phase2/windows/guides/` | Done |
| Validation against the real 0.87.0 compilers | `phase2/tools/storycheck.py`: all 78 stories, both compilers, same bytes | Done (0 failures) |
| Phase 1 errata | TEST_PLAN §0 rule 2 (snapshot byte order); raw actor notation `2A`/`2B` → `20`/`21` (TEST_PLAN, INTERACTION_REFERENCE, RAW_COMMAND_REFERENCE §1 Notation) | Fixed |
| TEST_PLAN coverage map | [TEST_PLAN.md §8](TEST_PLAN.md#8-phase-2-lab-coverage) | Done |

### Static vs in-game

| Kind | What is established |
|---|---|
| STATIC (done) | All 78 stories compile to identical bytes with `storyc.py` and the game's own C++ compiler; only documented shots, marks, animations and safe raw opcodes are used; the snapshot reader returns every planted value of a synthetic snapshot (Linux and Windows builds); the `.bat` files install, keep, update, remove, find the game and hand the snapshot to the reader correctly with a stand-in game on GitHub's Windows machine |
| IN-GAME (done) | Snapshot 1: the snapshot facility works with the distributed exe; LAB 00 installs and plays; the animation, camera, mark, stage, victory and own-animation tables were read (tag SNAPSHOT 1) |
| IN-GAME (not done) | Everything visual: no shot, animation, mark, walk, effect or experiment has been *seen* yet. The Follow-up Lab (81 codes) covers what is still needed (TEST_PLAN §9) |

## Constraints honoured (Phases 1 and 2)

| Constraint | How |
|---|---|
| Do not modify the game engine | No file outside `nmu-lab/` and the new workflow file was changed; the game, mod, compilers and roster are read only |
| Do not modify `main` or overwrite previous work | Phase 2 is on its own branch from the Phase 1 branch |
| Do not invent IDs or capabilities | Every number in a lab story comes from the compiler's own tables (checked by `storycheck.py`) |
| Do not brute-force | Only the 44 documented shots; no unknown opcode; raw places 9–15 only (source-verified scene indices) |
| Avoid save-mutating opcodes | `0x80`, `0x90`, `0xA0` are refused by the generator and by the checker |
| Do not overwrite saves or story files | Install never replaces a file without the lab marker; remove deletes only marked files; tested in CI |
| No ROM or game assets | The packager refuses ROM and snapshot files; the instructions say never to upload snapshots |
| Never claim in-game results | Every document and package says "statically validated, not run in the game" |

## Open questions after snapshot 1, and the test that answers each

| # | Question | Status / test |
|---|---|---|
| 1 | Why does `laugh` look like a collapse on Vince McMahon? | **Explained:** ID 14 is the "dazed after a move" animation on everyone. Confirm: LAB F01 (optional) |
| 2 | What do the 61 animation entries hold? | **Answered** (SNAPSHOT_1_FINDINGS §2) |
| 3 | What do the unknown animations look like? | 21 IDs + 4 doubtful: LAB F03–F05 (Austin only) |
| 4 | Can a scene show a finisher on someone? | Stock pairs exist (Stunner 32 + 33, reversal 31 + 36): LAB F02 |
| 5 | What camera moves exist, and which glide? | **Answered** (37 unused moves; motion and length of all): look of the new ones: LAB F08–F10 |
| 6 | Where are the marks, and which are useful? | **Answered** (coordinates, facing 4096 per turn). Custom positions (priority 1) make stock marks secondary |
| 7 | Can one actor be removed? | Mark 98 (far away) likely hides him; custom positions do the same |
| 8 | Self-closing bubbles, fades, other venues' stage sets, entrance effects | LAB X15, X14, X01, X09, X10 (optional) |
| 9 | Does F6 work during scenes? | LAB C15 (optional, low value) |
| 10 | Does a new add-on mod load beside the main mod in 0.87.0? | The build path is proven (a shipped mod rebuilt byte-identical). Loading: the step 1 test story |
| 11 | Can new animation data be added? | Promising: the program already loads folder animations that are not in the game (RESEARCH_REPORT §7.3, priority 8c). Spike at step 3 |

## Risks

* Phase 1 risks: [RESEARCH_REPORT.md §6](RESEARCH_REPORT.md#6-risks).
* Phase 2: the snapshot path is passed to the game as a narrow (ANSI) string; a lab folder with unusual characters
  could fail (the `.bat` says so and suggests a plain path). The experimental hall-effect stories X11–X13 may crash
  the game (they are run last; a crash costs only that story).

## Decisions needed from the NMU team

| Decision | Options | Recommendation |
|---|---|---|
| Review the Phase 2 pull request | Approve / request changes | Review the toolkit, then run the first session |
| Next in-game session | The step 1 add-on test story (about 10 minutes), once built; the Follow-up Lab is not a prerequisite (TEST_PLAN §9.0) | F02 and F03–F05 later, before step 3 |
| Rename `laugh` | Needs a program build (compilers are in the program) | Document only; use ID 14 knowingly |
| Which set becomes the Commissioner's Office | Hall (doors, facing spots) / locker room (8 spots) | Decide from the snapshot's marks (SNAPSHOT_1_FINDINGS §6) and production footage |
| Art policy | NMU-original low-poly art | Required: no redistributed game assets |
| Scene-only story nodes (a segment without a match) | Optional; needs a main-mod change, so an upstream question / keep throw-away matches | Keep throw-away matches for now |
| M4.5 R3 | R2 passed in the game (T0, T3, T4, T5; static five IN-GAME VERIFIED); the first dynamic demo ran without a crash. R3 (0.6.3): CROWD 0 + the four-on-one demo, not seen in the game. Next: NMU's test of T0 + "NMU M45 DX ASSAULT" | M4.5 closes only on NMU's approval of the dynamic demo; demos A/B/C stay on hold (replaced by it); milestone 5 ON HOLD |
| M4.5 R4 | NMU tested R3 (2026-12-19): no crash, five on screen, match loads; entrance-to-pre-assault APPROVED. Standing assault, rope stretch, crouch freeze, ground contact and the ending failed, all JSON causes (1876 = 0x2E64 rope hold by a hex slip; 5044's ~62 lunge from 74 out; knockdown files on a lying man; clothesline hold; standing kick on a lying man; a mark outside the ropes). R4: JSON only (add-on 0.6.3 unchanged), sections 1–8 identical, one hit at a time 64 frames apart, three shots, no walks after the attack; check.py strike-pair exemption bug fixed (+ R56 row / passing distances). Not seen in the game | M4.5 closes only on NMU's approval of R4; milestone 5 ON HOLD |
| M4.5 R5 | NMU tested R4 (2026-12-19): largely the wanted result; Triple H's punch + Austin's knockdown and the lying hits worked; the other three punches didn't land (no reaction to 23), kicks evenly and too far apart, reactions too big. R5: JSON only; Triple H's punch alone, then seven kicks at uneven 15–29-frame gaps with mostly small lying hits (lengths measured in the R4 recording); host test logs restarts. Not seen in the game | M4.5 closes only on NMU's approval of R5; milestone 5 ON HOLD |
| M4.5 | **APPROVED by NMU in the game (2026-12-19)**: R2 static five-wrestler scene and the R5 dynamic DX demo (add-on 0.6.3, `ee42828`; its recording is the production reference) | Closed; demo not to be changed |
| M5.1 | Native backstage production (JSON only, add-on 0.7.0 unchanged): five demos T1–T5 for hall, locker room, bar, parking lot, boiler room; `directing/NMU_BACKSTAGE_LOCATION_LIBRARY.md`; static checks 293 OK / 0 FAIL | **Static only; not tested in the game; nothing VERIFIED; not complete until NMU approves.** M5.2, T6, 6–8 wrestlers not started |
| M4.6 | Championship entrance captions: BELT's optional third value (title 0–6) shows the game's own title line on the entrance caption (add-on 0.7.0, reference §2.9). **Title line IN-GAME VERIFIED (2026-12-19).** The test's faults were the demo's: a listed role skipped the save's World champion (Triple H → The Rock), and a cast-less closing `place ring` left the game's own drifting view. Jericho's belt was there in the recording. R1 (JSON only): single-Superstar roles, one fixed closing CAM; permanent camera ending standard (reference §4.2). **R1 APPROVED by NMU in the game (2026-12-19): M4.6 closed** | Next milestone on NMU's instructions; 6–8 wrestlers and M5 ON HOLD |
| Upstream relationship | Keep NMU changes as small, separate files and hooks | Recommended, to merge future upstream releases |

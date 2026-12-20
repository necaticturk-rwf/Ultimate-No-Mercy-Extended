# Session Handover — NMU Cutscene Lab

For the next person or AI session continuing this work.

## Where things are

| Item | Value |
|---|---|
| Repository | `necaticturk-rwf/Ultimate-No-Mercy-Extended` (fork of `shadynightinteractive/ultimate-no-mercy`) |
| Phase 1 branch | `nmu/cutscene-lab-research` — research documents; [PR #1](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/1) (not merged) |
| Phase 2 branch | `nmu/cutscene-lab-phase2` — from the Phase 1 branch; the verification toolkit in `nmu-lab/phase2/` and `.github/workflows/nmu-cutscene-lab.yml`; its PR targets `nmu/cutscene-lab-research` (not merged) |
| Base | `e070b87` (= upstream v0.87.0 `7d2809d` + `importer-research/`) |
| Changed files | `nmu-lab/` and (Phase 2) `.github/workflows/nmu-cutscene-lab.yml` only |
| Upstream state on 2026-12-11 | `main` = tag `v0.87.0` = `7d2809d`; nothing newer |
| Downloads | pre-release `nmu-cutscene-lab-phase2`, rebuilt on every push to the Phase 2 branch (links in `phase2/README.md` §2) |

**Objective (clarified 2026-12-15):** extend the existing Story Mode JSON system itself (environments, animations,
moves, interactions, cameras, positions, props, audio and effects). Do not build a standalone studio, editor or
separate application. Keep every change backward compatible: existing stories must compile to the same bytes. The
roadmap is RESEARCH_REPORT §7.

The user works only through Claude Code on the web and GitHub: no local tools, no terminal. Everything they run
must be a download from GitHub that works by double-clicking on Windows, with Ultimate No Mercy 0.87.0 installed.
Merge nothing without their approval.

To check upstream again:

```bash
git ls-remote https://github.com/shadynightinteractive/ultimate-no-mercy
```

## Rules this project follows

1. Phases 1–2 change no engine file. Later phases may change the **mod** (`mod/src`, `mod/recomp`) and the
   **compilers** (`mod/gen/storyc.py` + `exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp`, which must stay
   byte-identical). Do not edit the decompiled game (`exe/WWFNoMercyRecomp/src/game/lifted.cpp`).
2. Never invent IDs. Cite a table or a test for every number.
3. Tag every finding: SOURCE VERIFIED, DOCUMENTED, REQUIRES IN-GAME TEST, NOT SUPPORTED or UNKNOWN.
4. Never claim an in-game result without the tester's report or recording. Keep "static" and "in-game" apart.
5. Do not brute-force opcodes or camera IDs. Dump tables first (the snapshot tool).
6. Never use raw `0x80`, `0x90`, `0xA0` (they change story save state).
7. No redistributed game assets, ROMs or snapshots.

## Phase 2 in one page

* **Snapshot (Task 1):** the shipped program already reads `WCW_QUIT_AFTER` and `WCW_QA_STATE`
  (`main.cpp:1531-1560`, `crash_report.cpp:466-468`). `1 - Take a snapshot.bat` sets them for one start, the tester
  waits in LAB 00, the game writes `snapshot_<time>.rdram.bin` and closes, and `nmu_extract.exe` writes
  `reports\snapshot_<time>\report.txt` + nine CSVs. Byte rule: N64 address `A` is at file offset
  `(A − 0x80000000) XOR 3`.
* **Labs (Tasks 2–4):** 88 stories, 577 test codes, all from `phase2/tools/labgen.py`. Edit the generator, never
  the JSON; `labgen.py --check` in CI catches stale files. `labs/manifest.json` maps codes to TEST_PLAN IDs.
* **Snapshot 1 (2026-12-15):** the user's first run worked. Its results are in
  [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md). The tests still needed are the **Follow-up Lab**
  (`followup_stories()` in labgen, LAB F01–F10, 81 codes, `7 - Install Follow-up Lab.bat`, `NMU-Lab-5-Follow-up.zip`;
  TEST_PLAN §9). Most older lab stories are retired, but kept in the toolkit. Since the 2026-12-15 re-ordering
  the Follow-up Lab is optional for priorities 1–5 (TEST_PLAN §9.0).
* **Validation:** `phase2/tools/storycheck.py` (both compilers, same bytes, lab rules), `extractor/test_extract.py`
  (synthetic snapshot), `tools/test_windows.py` (packaged `.bat` files against `extractor/fake_game.c`, on
  `windows-2022`).
* **Packages:** `phase2/tools/package.py`; the workflow publishes them as the pre-release.

## Code map (the places you will need)

| What | Where |
|---|---|
| Scene interpreter | `lifted.cpp:134800` `run_scene_commands` (N64 `0x8010D29C`) |
| Per-frame waits | `lifted.cpp:137096` `wait_scene_command` (`0x8010DF98`) |
| Sequencer | `lifted.cpp:138397` `play_scene_script` (`0x8010E648`), sequences `0x29`–`0x2E` |
| Camera framing | `lifted.cpp:136370` `frame_scene_shot`; `68752` `move_menu_camera`; `68661` `select_menu_camera_move` |
| Animation resolution | `lifted.cpp:136449` `show_scene_cast`; `142855` `update_entrance_actor` (mode -14); `74332` `actor_animation_file` |
| Story actors (belt, object) | `lifted.cpp:177668` `update_story_scene_actor` |
| Places | `lifted.cpp:134886-134941`; `136509` `set_scene_stage` |
| Marks | `lifted.cpp:134375` `put_scene_slot_on_mark`; table `0x801259AC` |
| Cast names and belts | `lifted.cpp:88027` `fill_cast_names`; `134673` `set_belt_carrier` |
| Victory scenes | `lifted.cpp:134253` `pick_victory_scene`; table `0x80125988` |
| Table addresses | `lifted.cpp:12041-12095` |
| Custom story runtime | `mod/src/story.c` (install 346, stop 411, start 472, camera cut 748, scene ops 771) |
| Hooks | `mod/recomp/hooks_recomp.c:74-114` (scene draw, stage guard), `665` (video), `688-694` (story patches) |
| Compiler | `mod/gen/storyc.py` (tables 59-120, `Scene` class 246-480, `Pack` class 545+) |
| Set geometry redirection | `mod/src/arena.c:330-379`; `mod/src/arena_entrance.c` |
| Titantron in scenes | `mod/src/tron.c`, `mod/src/media.c:410` |
| JR / King models | `mod/src/announce.c` |
| Free camera | `libs/AkiMods/mods/camera/` |
| Animation file names (from source) | `0x313B` dazed after a move (`lifted.cpp:77029`, state 46); `0x2E70` / `0x2E71` strike reversal (`tools/lift/names.json:18699`, `:18753`); `0x37EE` / `0x37EF` Stunner (`native_test/tools/export.py:20`) |
| RAM snapshot switches | `exe/WWFNoMercyRecomp/src/main/main.cpp:1531-1560` (`WCW_QUIT_AFTER`), `crash_report.cpp:466-468` (`WCW_QA_STATE` → `<x>.rdram.bin`), `152-167` (`dump_memory`) |
| Crash / freeze snapshots | `crash_report.cpp:253-264` (`crash_reports\<kind>_<time>_rdram.bin`), folder per `arcade_host.cpp:26-31` |
| QA stories / scenarios | `qa/stories_test/`, `qa/scenarios/story_*.json`, `qa.ps1` |
| Phase 2 toolkit | `nmu-lab/phase2/` (see its README) |

Line numbers are for `7d2809d` (identical at `e070b87`).

## What to do next

**Priorities (NMU, 2026-12-15):** 1 XYZ positions, 2 facing, 3 camera eye and look-at, 4 fixed cameras and controlled
moves, 5 walking paths, 6 environments, 7 belts and props, 8 animations and synchronized moves, 9 audio, lighting and
effects (RESEARCH_REPORT §7.3).

**Delivery finding.** The program and the main mod cannot be rebuilt from this repository (`PUBLISHING.md`), so
compiler or `story.c` changes cannot reach the user. A **separate add-on mod** can (RESEARCH_REPORT §7.1).
* The build path was proven in scratch: the vendored `RecompModTool` (`exe/WWFNoMercyRecomp/lib/N64ModernRuntime/N64Recomp`,
  `cmake -G Ninja`, target `RecompModTool`) plus zig 0.14.0 (PyPI `ziglang` wheel) rebuilt `aki_camera` for No Mercy
  with `libs/AkiMods/build.ps1`'s flags.
* `mod_binary.bin` and `mod_syms.bin` matched the shipped `assets/mods/aki_camera.nrm` byte for byte.

**External research (2026-12-15).** [EXTERNAL_RESEARCH.md](EXTERNAL_RESEARCH.md) ranks what community projects offer.
Read §2.1 (the F6 camera mod's matrix override, a proven hook), §2.2 (decomp facts: facing units, pair spacing) and §3
(roadmap changes) before writing the add-on. Upstream `aki_modelimport` does not fit 0.87.0 (§2.5).

**Milestone 5.1 (2026-12-19), JSON only; add-on 0.7.0 unchanged, no new ZIP: Native Backstage Production.** NMU asked to bring
the game's five backstage sets (hall, locker room, boiler room, bar, parking lot) into the directing workflow: compatibility
research, five short independent non-canon demos (T1 Hallway: Triple H + Vince; T2 Locker Room: Triple H, X-Pac, Road Dogg,
Mr. Ass; T3 Bar: Bradshaw + Faarooq; T4 Parking Lot: Austin + Rock with FOLLOW; T5 Boiler Room: Mankind + Raven with the
approved Stunner), `NMU_BACKSTAGE_LOCATION_LIBRARY.md`, no new add-on, no PR/merge, no M5.2, no T6, no 6–8 wrestlers. Work
branch is NMU's `claude/peaceful-einstein-p3z5tg` (the harness named another branch; NMU's was used). The add-on is place-independent
(source read), so the commands run backstage; the open question is how they look. Marks, doors and the native camera eyes came
from NMU's re-uploaded Snapshot 1 CSVs (not redistributed; the 42 marks and 44 shots used are in
`directing/data/backstage_geometry.json`, tiers EVIDENCE / INFERRED). `directing/tools/gen_m51.py` writes the five stories;
`check.py` (293 OK, 0 FAIL) checks them (both compilers byte-equal, add-on model vs C host test with the real marks, endings,
**backstage camera-region check**: every fixed eye is a native eye, near one, or on a native sight line). Read
`directing/NMU_BACKSTAGE_LOCATION_LIBRARY.md` (per-place data, rules B1–B11, JSON examples, **nothing VERIFIED**) and
`directing/M51_BACKSTAGE_COMPATIBILITY.md`. **Status: see the M5.1 R1 paragraph below: IN-GAME VERIFIED / APPROVED (2026-12-20).**
(R0 text; superseded by the R1 approval below.) Known risks at R0: Vince's start (0, 170) in the hall is an inferred
floor; X-Pac/Road Dogg offsets are 35-unit extensions; walls/decor are unknowable statically; `CROWD 0` and `{"music":"on"}`
backstage and the `drink` animation are untried; T4 FOLLOW offset and the door-3 exit; T5 Stunner fall area.

**M5.1 R1 (2026-12-19), backstage audio; JSON only, add-on 0.7.0 unchanged.** NMU played T1–T5 (five recordings, `/mnt/user-data/uploads`,
not in the repo): no visual problem; sound too quiet in T3–T5. Measured (`directing/M51_R1_AUDIO_REPORT.md`): T2/T4/T5 digital silence
(48/38/41 s), T3 `CROWD 0` at level 14 = steady −63 dBFS (the loop **works** backstage; the level was the fault: channel volume is linear,
128 ≈ −44 dBFS, the loop cap), T1 backstage song −18 dBFS, T5 Stunner silent (scene ANIM/MOVE play no impact sound). R1 JSON (`gen_m51.py`):
loop 128/100/112/96/128 (T1–T5), T1 song MIX 28, T2 very faint song MIX 10, cues 73/74 as soft murmurs in T1 and T3 (type unverified);
no closing taper (the game restores its own level at scene end). `check.py` 293 OK. 
**NMU TESTED R1 IN THE GAME AND APPROVED IT (2026-12-20): M5.1 is IN-GAME VERIFIED / APPROVED** (visuals of the five demos and the R1 audio). The library was updated to v1.0: what the five demos used is VERIFIED; unused items (other doors, ORBIT, marks/shots no demo used, other physical moves) keep their old tiers; the known limitations are kept. NOT verified: T6 / five wrestlers backstage, 6–8 wrestlers. The R1 dBFS figures stay estimates (the R1 recordings were not measured). **Recorded for a later milestone, not approved, not started:** the `SOUND` command (add-on change, candidate 0.8.0; sound-ID catalogue test first; `directing/M51_R1_AUDIO_REPORT.md` §5, library §12.4). The approved JSON files and add-on 0.7.0 are not to be touched. **Next: wait for NMU's instruction for the next milestone** (nothing started: no M5.2, no T6, no SOUND).

**Milestone 4.5 Revision 1 (2026-12-18), add-on 0.6.1: diagnostic build.** NMU tested M4.5: all three demos went to
a white screen and the game crashed (log: the add-on's note 60014 "before" the spawn, no 60024 "after"; the game
thread stalled, memory grew ~15 MB per few seconds, then an access violation writing at 0x254D89F0000 under 5 exe frames).
So the one-frame match build `build_slot_model(slot, id, costume)` in the scene's set-up frame, while the front end
still loaded its own four, never returned. "Safe", "no leak", "never crashes" in the 0.6.0 docs were simulation only:
marked unverified. R1 (`directing/M45R1_ROOT_CAUSE.md`): the extra is queued and built only after the scene's four
are loaded (countdown 0, loaded = wanted, load lock 0x800F6364 free), one game call a frame, in the front end's own
order (stream; build_slot_model(slot, 0, 0); superstar_packed_looks → unpack_costume_looks → superstar_size →
copy_actor_looks → build_model_from_looks → set_slot_loaded_id; load_actor_moveset; run_slot_load_step 0, 1; pose),
with a flushed log line before and after each call (45ccs, reference §2.8.10); new block DIAG (kind 17: 1 check only,
2 build but never show). ANIM 1–60 reverted to 0.5.0 (approved M4R2). Staged tests T0 (M4R2 demo) … T5 (four natives
+ Mr. Ass, static wide shot); demos A/B/C moved to `directing/stories/on_hold/`. `4 - Roll back to M4R2.bat` restores
the released M4R2 .nrm (CI downloads it and checks sha256 38b43798…). check.py 126 checks pass (static only). First
fallback if slot 4 fails in the front end: the main mod's announcer method (mod/src/announce.c). Status: M4R2
APPROVED; M4.5 FAILED; R1 IN DEVELOPMENT, **not seen in the game**; extra capacity EXPERIMENTAL; M5 ON HOLD; 6–8
actors not a goal. **R1 in the game (2026-12-18):** T0, T1, T2 passed; T3 crashed: last checkpoint 45224 (before `build_slot_model(4, 0,
0)`), no 45234; ~10 s with no game update, then an access violation writing game address 0 (fault = rdram + 0x80000000;
lift_mem.h mapping); the same exe frames as M4.5 (+0x155955 ← +0x106DD6 ← +0xB0D786 ← +0xB99336 ← +0xFF6E9) → timing and
Superstar id ruled out; no live mod code in the chain (the main mod's replaced textures / skeleton / file-read functions
not involved). The model layer has 32 slots (mod/src/six_addrs.h, slots.c builds 4+ in matches); differences for slot 4
in the front end: one-time per-slot init only for $gp slots, six-engine count ≤ 4, no graphics-thread wait
(M45R1_ROOT_CAUSE.md §12). Next: the crash-time dump crash_20261218_233249_rdram.bin (slot 4's arrays, the N64 stack:
which sub-call), else an R2 split diagnostic (T0 + T3). M4.5 R2: IN DEVELOPMENT; M5 ON HOLD.

**M4.5 R2 in the game and the dynamic demo (2026-12-19).** NMU tested R2 (0.6.2, `4c7bc7f`): T0, T3, T4, T5 passed;
the log's checkpoints match the expected sequences exactly (step 1b 45364/45374/45384, release 45524 → 45564 → 45574 →
45534), no reject lines, no crash. Static five-wrestler scenes are IN-GAME VERIFIED (M45R1_ROOT_CAUSE §14). Then, JSON
only (add-on unchanged, no new package, commit `[skip ci]` so the verified R2 release is not rebuilt):
`directing/stories/nmu_m45_dx_ambush_dynamic.json` ("NMU M45 DX DYNAMIC", non-canon), one `place ring`: Austin's promo
(shots from the front-left, the aisle out of frame; Mr. Ass, EXTRA 4, waits in the aisle from the start), Triple H's music
(MUSIC 1, MIX 160/48, CROWD 79 at 60), Triple H and Mr. Ass in the aisle, Mr. Ass's own taunt (ANIM 4 18 −1), both walk
down together (XWALK beside Triple H's WALK, FOLLOW 4), apron cut (EXTRA −1), both climb in (ANIM 2122 −1), Mr. Ass's
two-point XWALK around Austin's left (FOLLOW 4), music out, face to face, X-Pac (right apron) and Road Dogg (left apron)
climb in and walk up, Austin turns (five on screen), Mr. Ass speaks (narrator bubble + ANIM 4 4 / 0), Austin TURN 1004,
Mr. Ass steps in (XWALK) and gives the Stunner (MOVE 4 0 4318 4319 1), ANIM 4 2171 chained, final wide with the four's
taunts (ANIM 18 −1). Only animation files already seen in the game. Facts used: a scene wrestler is not on screen until a
step names him (`on_screen` = the scene's screen mask), so no hiding is needed; the extra is always on screen after EXTRA,
so the promo shots look away from the aisle (checked with a frustum script in scratch); walk targets after a climb are
≥145 units inside the apron line (the climb's end point is not measured). check.py: the demo is test 6 (CP_WANT[6] =
CP_WANT[4]); all 145 checks pass (static only); the backward-step failure now names its first frame and wrestler.
Status (2026-12-19): M4R2 APPROVED; M4.5 APPROVED (R2 static five, R5 dynamic demo); M4.6 (0.7.0) built, not tested in the game (see above);
6–8 not tested; M5 ON HOLD.

**M4.6 R1 (2026-12-19), JSON only; add-on 0.7.0 and the M4.6 release unchanged.** NMU tested M4.6 (47 s recording +
log): no crash, the match loaded, checkpoints 45600/45601/45603, and the captions right: World Heavyweight (first entrant),
Intercontinental (Jericho), none (Kurt Angle), Hardcore (Holly, no belt). **Title line IN-GAME VERIFIED.** Three reports:
(1) The Rock entered first: the role was a list `["triple_h", "the_rock"]`; a listed role skips the player, the partner
and the champions the engine picks (roles 2/3; `story.c` `story_recast`), and in NMU's save role 2 of the World story is
Triple H (their 2026-12-18 RAM dump: roles `0004 0000 0101 0000`, and T5's `["triple_h", "shawn_michaels"]` had become
Shawn Michaels). Fix: single-Superstar roles (rule R57). (2) "Jericho's belt not visible": it was there (recording
0:16 strap on his back, 0:18–0:21 gold belt on his left shoulder); `belt_pictures` 0x80052CEC = 0x27, 0x29, 0x2B, 0x2D,
0x2F, 0x35, 0x31, 0x33, 0x37 (dump). No change. (3) The ending camera drifted behind the announce table: the demo ended
on a cast-less `place ring`, which compiles to no camera command (`storyc.py` step), so the game's own place view played
(log: eye (0, 70, −1800)). Fix: Holly at the aisle top (POS 0 0 790 180) and one fixed CAM (110, 340, −60) → (0, 128,
790) (M4R2's approved aisle shot), held 60 frames. NMU's permanent rule: reference §4.2 (K1–K7, R58); check.py's "camera
ending standard" checks the M4R2, DX and M4.6 demos (all pass; the old M4.6 demo fails it). Static: 184 OK. **NMU tested R1
in the game (2026-12-19): "testler başarılı". M4.6 APPROVED / closed** (add-on 0.7.0, pre-release `nmu-directing-m4-6`,
`22a8dfe`; R1 demo `b35e949`). The camera ending standard is in-game verified with M4R2's aisle shot. Next: wait for NMU's
instructions; 6–8 wrestlers and M5 ON HOLD.

**Milestone 4.6 (2026-12-19), add-on 0.7.0: championship entrance captions.** NMU approved M4.5 in the game ("M4.5'i
resmen onaylıyorum"): R5 (`ee42828`, add-on 0.6.3, pre-release `nmu-directing-m4-5-r3`) is IN-GAME VERIFIED / APPROVED;
its recording (`Ultimate No Mercy 2026-12-19 15-15-07.mp4`, not in the repo, not analysed) is the production reference
for five-wrestler dynamic scenes; do not change that demo. M4.6 request: the game's own entrance caption should show the
championship line ("World Heavyweight Champion") above the name in Story Mode, as in a match, with no overlay.
Mechanism (KAYNAK, lifted.cpp read-only): `draw_entrance_caption_texts` (func_80107D84, 118904) draws the title line only
when `title_on_the_line` (0x8055072C) ≥ 0, using `entrance_caption_belt_texts[carried_belt(id, costume)]`; `carried_belt`
(func_80107C08, 118855) reads the scene's belt carriers (0x800A9984 / 0x80097EB8 / 0x80091CB5) when `menu_context` == 8.
Story scenes have `title_on_the_line` = −1 (RAM dumps), hence name/nickname only. Texts (RAM dump 0x801254F0, LOG):
0xF11B World Heavyweight, 0xF11C Tag Team, 0xF11D Intercontinental, 0xF11E European, 0xF11F Hardcore, 0xF120 Light
Heavyweight, 0xF121 Women's (titles 0–6, same order as save.c / storyc BELTS). func_80107D84 has no compiled hook place,
so 0.7.0 lends the value inside the frame: BELT's optional third value sets a per-scene title for wrestler 0–3; in the
stage hook at FE_SEQ 0x2B, just before `run_entrance_step`, while the caption timer is on, `menu_context` == 8, the
white-out has not begun (`save_screen_kind` even, fade < 0xDF) and the entrant is that wrestler, it sets
`title_on_the_line` and (when the carriers don't already give that title: no belt, Austin's 0→7) carrier entry 0; both
are put back at the next frame's first hook and at the stage hook's start, and reset at scene set-up, 0x2E and outside
scenes. No new hooks or imports; nothing written to the save, title records or `story_cast_belts`. Log: checkpoint 60 →
heap note 45600 + wrestler, once per scene. Test story `stories/nmu_m46_title_captions.json` ("NMU M46 TITLE CAPTIONS":
Triple H belt 0 + title 0, Jericho belt 2 + title 2, Kurt Angle no BELT, Holly no belt + title 4; normal match).
check.py: caption model in host_test (ENTI / CAP / TEND), title_checks per demo, a unit scene (Austin remap, −1, 7, no
title), existing stories unchanged; 180 OK; mutation tests (no put-back → 104 BAD; no white-out guard → BAD in the demo).
Residual (OYUN TESTİ GEREKİR): the caption's first frame and the white-out's last ~2 frames show the game's own line;
belts 1–6's look unverified. Reference §2.9. Status: M4.6 NOT TESTED in the game; not complete until NMU approves; 6–8
wrestlers and M5 ON HOLD.

**M4.5 R5 (2026-12-19), JSON only; add-on 0.6.3 and the R3 release unchanged.** NMU tested R4 (recording 105 s, log
clean: cleanup 45524 → 45564 → 45574 → 45534): "largely the result we wanted". Kept: Triple H's punch (5044 from 135) +
`2567 1 10` (lands ~22 frames in), the lying hits. Asked: no other standing punches (they didn't land; Austin showed no
reaction to scene 23 "hurt"), kicks faster, uneven, no fixed order, smaller reactions. Measured in the R4 recording (±2
frames): punch ~40, kick 6867 ~31 (foot out ~10, no drift), 2901 ~12 (small), 2902 ~23, 2903 ~33. R5 (scratch gen5.py
from gen4.py; sections 1–8 identical, 339 steps): cut straight to the knockdown shot (Triple H to 135, Mr. Ass placed at
(−60, −140) by EXTRA −1 at the cut, X-Pac/Road Dogg stay at 110: shot re-checked, lying body 0% covered); ground cut 40
frames after the punch; seven kicks X, R, M, X, T, R, M at gaps 18, 15, 27, 17, 21, 29, reactions 2901, 2901, 2902, 2901,
2901, 2902, 2903 at +10, each after the previous one's measured length; R4's ending. host_test: measured lengths
(0x41E3, 0x3265–0x3267, 0x3AC4) and a restart of the same animation now prints an OV line (func_800E609C as the add-on
calls it records the record; the host's own draw calls use host_anim_file). All checks pass (static only). Status: R5 NOT
TESTED; M4.5 not closed until NMU approves; M5 ON HOLD.

**M4.5 R4 (2026-12-19), JSON only; add-on 0.6.3 and the R3 release unchanged.** NMU tested R3 ("NMU M45 DX ASSAULT";
recording 146.4 s, 60 fps; log): no crash, match loads; sections 1–8 (entrance to pre-assault) APPROVED by NMU; the rest
failed. Recording analysis (reference §2.5.1, §2.8.12): 5044 carries the puncher ~62 forward (measured, ±15), so 74 out
went through Austin; 5031 spins him ~180°; the 0x3115 series are knockdowns (2567 seen working standing; 2565/2566 on a
lying man lift and drop him); **`1876` was a hex slip: 0x2E64 (state 9's apron tag man, rope-hold frame events), not
0x2E54** — rope stretch 88.50–90.5 s = its sim interval exactly (`set_rope_holder` picks the rope by the hand's quadrant at
any distance, `pull_ropes_to_holders` each frame, released when the file changes); 0x2E54 itself is state 5's running
collision (misleading "punch" alias); `2762` was another slip (0x31CA = 2746); the crouch freeze was the clothesline
MOVE's end 1 hold during long walks; 6867 is a waist-high kick (no contact on a lying man; leg out at ~9–10 frames); the
R3 back mark (−110, −245) was outside the ropes. R4 (scratch generator, not committed; sections 1–8 copied byte-for-byte
from R3's gen2.py, 339 steps compared identical): marks 135 out (post-punch 73; neighbours 103 apart); Mr. Ass → X-Pac →
Road Dogg → Triple H (Austin keeps facing Triple H; the knockdown drops him back along −z, kept clear: Mr. Ass XWALKs to
(−60, −140) with Road Dogg's punch, 128 frames after his own, since XWALK ends an ANIM without keeping the body);
attacker `5044 −1 0`, Austin `23 −1 10` ("hurt"), 64 frames apart; Triple H's punch with `2567 1 10` held; ground cut:
small POS (≈17) to ~100 from the body, kicks one at a time `6867 −1 0` + `2901/2902/2903 1 10`, 64 apart; Triple H's taunt
`ANIM 1 18 −1`; final in the ground shot. Shots chosen with a scratch on-screen box-overlap metric (front/side of Austin
only): (−475,275,399)→(−10,225,0), (310,275,537)→(0,225,0), (−599,470,−160)→(0,235,0). check.py: the strike-pair
exemption fell back to frame 0 when the pair's OVs weren't on one frame (whole scene exempt) — fixed to the step's own
frame; that exposed three NMU-approved spots in sections 3–6 (row 70, aisle file 81.6, apron pass 78), so R56 classes:
standing 100, passing walker 75, side-by-side row 65. host_test: 0x3AC4 lunge-62 and 0x3117 fall models (test only).
All checks pass (static only). Open: real lengths of 23 / 5044, the lunge, 2567's last pose, the body's spot; a real stomp
needs a match-time dump (move 4510). Status: R4 NOT TESTED; M4.5 not closed until NMU approves; M5 ON HOLD.

**M4.5 Revision 3 (2026-12-19), add-on 0.6.3.** NMU played the dynamic demo: no crash, five on screen, segment and match
fine; asked for a real four-on-one, all four DX entering, no loop, no frozen poses, continuous crowd. Findings (recording:
frames + audio RMS; reference §2.8.11): the aisle pair was Shawn Michaels (hhh list fallback; Triple H held by another role)
and Mr. Ass; X-Pac/Road Dogg's ring appearance was the demo's choice; the looped "bodyslam" was `ANIM 4 4 0 0` (an
extra's 1–60 value indexes HIS animation table, func_800E609C); the 2 s crouch was MOVE end 1; the silence: the crowd
loop (sound 0x57, handle 0x800484E4) is started only by `keep_ambient_sound_playing` via `play_crowd_cue(cue ≤ 0)`
(lifted.cpp:33466), called by matches, entrances and the after-match screen, never by a story scene; CROWD rejected cue 0,
so no command could start it. Fix: CROWD cue 0 → `func_80017568(0)` then MIX's loop level (`ambience_now`). Demo
rewritten (same file, "NMU M45 DX ASSAULT"; generator kept in scratch only): single-Superstar roles; all four at the
aisle top, walks (WALK + XWALK, FOLLOW), apron climb together, surround at 110, punches (5044/1876; Austin 5031, 2567,
2565, 2566 by direction), clothesline MOVE 1 0 3381 3383 with a chained give-back of Triple H, kicks 6867 with Austin's
lying hits 2901–2903 held, taunts (natives ANIM 18; Mr. Ass file 2762), crowd R49–R52 (no 85/86/87). Shots found by a
scratch search: level-ish (eye y 275–290), every head under the bubble line on start and end positions, nobody in front of
Austin. Stomp research: entries 222/223 = moves 4510/4530 (the R1 dump's per-wrestler tables at 0x804E34C0), 209/210 the
lying-man strikes; the file comes from `file 0x1F0` (NM_ANIMS 0x8015A700), present only during a match's set-up, so not in
the dumps: a dump taken during a match (or a log line) would give it. check.py / host_test: CROWD 0, chained ANIM 0, the
clothesline and lying-hit poses; 145 checks pass. Workflow tag moved to `nmu-directing-m4-5-r3` (R2's verified release
untouched). Status: R3 NOT TESTED; M4.5 not closed until NMU approves; 6–8 not tested; M5 ON HOLD.

**Milestone 4.5 Revision 2 (2026-12-19), add-on 0.6.2: diagnostic build.** The user sent both crash-time dumps (R1 T3
and M4.5; 58,720,256 bytes: RDRAM 0x80000000–0x807FFFFF then 0x81000000–0x84000000; words host order, bytes a^3,
halves a^2; never commit them). Slot 4 in both: 28 bones with draw objects, mesh pool filled, record and parts with
pictures, the main mod's palette ring (0x807F2C80) ending with slot 4's face/skin decals, extra parts all 0, loaded 0
→ the crash is inside `set_up_model_textures` phase 1 (the main mod's `skel_textures`, mod/src/skel.c:327) at
`keep_hand_pictures(slot)` (lifted.cpp:33232): its second `copy_memory(part palette, entry +0x10, 0x200)` with slot 4's
hand entry (0x804DD860 + slot × 0x50) all 0 writes to address 0 = rdram + 0x80000000, the fault address exactly.
`load_hand_meshes` (lifted.cpp:32948) sets entries (`set_entry_picture`, files at 0x80048468) and triple pools
(0x804DC660 + slot × 0x90, `allocate_triple_pool`) only for $gp slots; slots 0–3 filled, 4–5 empty in the dumps.
Corrections: K6 withdrawn (the main mod's 437 functions are compiled into the exe: `mod_native.cpp`, so "no live mod
code" excluded nothing); the "~10 s stall" is most likely the crash handler writing the report and dump (no long loop
in the dump). The main mod's `hands_frame` also covers slots 4–5 (span ≥ 6, match record +0xA0 is 0 there, not −1), so
the triple pools are needed once he is posed. R2: step 1b (own frame, after the stream) prepares missing entries/pools
for the extra slot; `hands_ready` checked before `build_slot_model` and before `run_slot_load_step(slot, 1)` (no call
when missing, checkpoint 39); freed in `extra_free` / the not-built hide path (`free_three_buffers`, `free_triple_pool`,
only what step 1b set, only while entry 0 is still its buffer; checkpoints 56/57). New checkpoints 36/37 (step 1b),
38 (entry 0's buffer and pool 0's points, value × 1024 = address). host_test: stubs for the four functions, a rule that
flags a build with empty hand entries (a negative run without the fix triggers it), XHANDS as a build call; check.py
expects step 1b in the sequence and no heap block left. Next: the user's T0, T3, T4, T5; if T3 crashes again, the last
checkpoint and a new dump point to the next missing per-slot preparation (other $gp-bound loops: lifted.cpp, e.g.
`load_morph_shapes` in venue mode 3).

**Milestone 4.5 (2026-12-18), add-on 0.6.0: extended actor capacity.** **(FAILED in the game: see R1 above.)** The user approved M4R2 in the game ("M4
Revision 2 tarafımdan oyun içerisinde test edildi ve onaylandı") and asked for a fifth wrestler. Finding
(`directing/M45_ACTOR_CAPACITY_REPORT.md`): the 4 limit is the compilers (storyc.py:255, arcade_stories.cpp:766), the
front end's scene layer (allocate_scene_actors 4 × 0x318, 4-entry arrays, loops of 4) and init_animation_streams ($gp
= 4 in the front end); the model layer under it has 32 slots. Built: the add-on's own extra wrestlers 4–7 in model
slots 4–7 (own 0x318 record, own stream, the game's build_slot_model / load_actor_moveset / pose_and_light_scene_actor
/ free_model_slot), never writing the scene's 4-entry arrays. New blocks EXTRA (kind 15: who 4–7, Superstar,
costume, x y z, facing; −1 move, 0 gone) and XWALK (kind 16: who, run, nn points, facing; nn 0 = turn); ANIM / MOVE /
FOLLOW / MUSIC / facings 1004–1007 take 4–7; BELT and the game's steps don't. Freed 2 frames after hiding (fade past
0xB0, place step, leaving the scene, new scene); refused when the heap / records / draw list are short; heap log
lines "600ks" (recomp_arcade_heap_note). Fix: ANIM 1–60 now go through the scene table 0x8012588C (0.5.0 used the raw
entry: the M4R2 demo's taunt may look different). No hook place for free_models_after_front_end (48 compiled places
only), so clean-up runs in the overlay hook. Demos A (visibility), B (directing), C (DX ambush, non-canon); check.py
five-actor, invalid-input, respawn and no-room checks (86 checks pass; 93 stories unchanged). Reference §2.8 (Turkish),
Studio handover §2.8.9. Release `nmu-directing-m4-5`. **Not yet seen in the game; M4.5 is not closed until NMU sees
five wrestlers and approves.** Open questions for the test: headgear of the match-style build, texture/heap room
(log 6005x = refused), the next match's load, strike distances (punch ~80, kick ~100; files 5044 / 5031 / 6867
untested).

**Milestone 4 Revision 2 (2026-12-18), add-on 0.5.0.** The user tested M4R (recording + log): progress, but the belt
was missing in Rock's entrance and appeared in the ring; Rock froze ~1.7 s after the climb-in and walked out of a fixed
frame; Austin's name showed in a speech bubble instead of the bottom name tag; Austin stayed crouched after the Stunner;
the taunt played 3×; Rock got up during the white fade-out. Measured: climb-in 2122 ≈ 39 frames (1.3 s, both climbs);
silent pause 90 frames ≈ 3.0 s.
* **Causes:** belt — the game's entrance reads `story_cast_belts` (0x800BD5A2, title + 1; `start_scene_entrance`
  lifted.cpp:134700 → `set_belt_carrier`), not BELT's costume bits (add-on). Freeze — PAUSE 90 after a 39-frame file;
  drift — a fixed CAM (demo JSON). Name tag — only the game's entrance shows it (`show_entrance_caption`, text item);
  the directed entrance used `tron` (demo JSON). Crouch — file 4318 ends crouched; −9 gave nothing visible. Taunt ×3 —
  scene animations loop for `wait 120`. Fade get-up — scene step 0x2E (`play_scene_script` case 46) redraws and
  `show_scene_cast` writes `stand` each frame; the add-on held only at 0x2A (add-on).
* **0.5.0:** BELT also writes the cast belt byte (saves and restores it at 0x2E; `set_up_story_match` clears all four
  anyway, lifted.cpp:89801–89804). At 0x2E: `keep_anims()` + `belts_put_back()`. ANIM: values 1–60 = the scene's own
  animation (`actor_animation_file` maps them per wrestler: 18 taunt, 19–21 taunt 2–4, 24 win taunt); end 2–9 = n plays
  then hold, −1…−9 = n plays then automatic release; delay −1 = chain (after his add-on animation's last play, or at once).
  Hooks, imports and the old commands unchanged; the M4R demo and the 93 stories check identical.
* **Recovery file:** `wrestler_state_78_recovering` (lifted.cpp:251054): after his own move the attacker plays 0x2F8B
  (ANIM 2171), then 0x2F7D (2157) with a slide turn. Used chained after the Stunner. **Unverified look.**
* **Demo** ("NMU M4R2 DIRECTING DEMO"; bubbles M4R2-2…8, no-bubble parts M4R2-1/5/9/10): BELT(0,0) + 2-frame pause +
  Rock's game entrance; aisle FOLLOW; apron cut; ANIM 2122 end −1 + FOLLOW from the apron eye (look y 225) + PAUSE 45 +
  WALK; promo CAM; cues 69/87/86; Austin's own game entrance (no MUSIC before it: the entrance restarts the song,
  `play_entrance_music`); Rock re-POSed facing the aisle, reaction CAM, cue 71; Austin aisle/climb/walk-up; two-shot +
  TURN; dialogue (cue 81); MOVE Stunner hold + ANIM(1, 2171, −1, chain) + PAUSE 140; wide CAM, cue 82, ANIM(1, 18, −1,
  chain), cue 77, PAUSE 120; Rock never named after the MOVE. No set match result.
* **Risks to watch:** during the game's entrance scene cast entry 0 shows the entrant (`set_scene_cast_entry(0, …)`), so
  Rock's model is rebuilt after `place ring` (belt re-attached from costume bits, `update_story_scene_actor`): a short
  pop-in is possible. Belt 0 in the game's entrance becomes 7/8 for some wrestlers (`set_belt_carrier`). Corner climb:
  NOT SUPPORTED (one file is not enough: slide + height). Name tag in a directed entrance / tag switch-off: NOT SUPPORTED.
* **check.py:** chain and play-count matching, release only from end < 0, no actor step during an add-on animation,
  16 fade-out frames at 0x2E (held value, frame ≥ len), entrance belt byte = BELT + 1, cast belt bytes 0 after the
  scene. `host_test.c`: 0x2F5A 40 frames, values 1–60 → 0x4400 + v. All pass. Reference §2.3/§2.5 rewritten, §2.7 ready
  recipes (12). Release `nmu-directing-m4r2`. **Not yet seen in the game; M4 stays open until NMU approves.**

**Milestone 4 Revision (2026-12-18), add-on 0.4.0 unchanged.** The user tested M4 (recording + crowd test + log): the
commands worked (belt on Rock's shoulder, Stunner aligned with no overlap, both held, release, get-up 2153), the
requests were choreography: real entrances (no wrestler appearing in the ring), Austin not left crouching, Rock never
getting up, a corner taunt, varied crowd cues, the crowd catalogue, complete documentation.
* **Stage → ramp → ring (SOURCE):** the game's entrance (seq 0x2B) is stage-only; the ring place draws the ramp, but
  0.87.0's ramp/stage heights (main mod `arena_ringstage`, generated from ROM models, not in the repo) are applied only in
  the match pose function `func_8012F9CC`; `ringstage_ground_at` is not exported; `func_8011E128` is match-only. A ramp
  walk would float or sink → not supported. The aisle from z ≈ 530 to 800 is match floor at y 0 (AISLE_Z 800), walls
  x ±140: walkable. Climb-in from the apron: state 111 (`lifted_changed.inc:18528`) plays 0x2F5A (ANIM 2122; 0x2F5B–F by
  ability bits). Floor → apron file not found: hidden by a cut.
* **Corner (SOURCE):** state 10 (lifted.cpp:238392) files 0x2F34–37 (from the ring), 0x2F3C (top), 0x2F3D–40 (apron),
  climb-downs 0x2F39/3A/41/42; the slide to the post is `start_placement_slide`, not in the files → not in scenes.
  Corner taunt = move 11240 "Taunt 008", file unknown, no Superstar has one. Fallback: an in-ring taunt by the corner.
* **Silent pause:** `5Bnn0000` = effect 11 (nothing) with byte 1 = nn hex frames; A cannot end it; no crowd cue (only
  effect 3, i.e. `{"wait"}`, calls `play_crowd_cue(0x4F)`). The user's "crowd sound 11" = the crowd test's 11th bubble =
  cue 79 = the `{"wait"}` boo.
* **Clock:** the M4 recording gives `{"wait": 190}` = 6.26 s, 180 = 6.0 s → 30 scene frames ≈ 1 s (R18's "60" was
  wrong); walk 120 units/s.
* **Same-run hazards (static simulation, reference R44 a–e):** POS then a walk; a stand on m+1 then a walk m→m+1; a
  release then a walk; a reposition in the run of a camera cut; BELT right before an entrance. Each fixed with a pause.
* **Crowd catalogue (reference §2.6):** measured from the crowd recording (bubble times from frame brightness; sound
  segments in digital silence): durations 1.6–5.45 s, RMS −15.3 … −25.3 dB; 75/83/84/88 digitally silent (likely a
  negative table entry, `crowd_cue_sounds` 0x80048238, ROM data: UNKNOWN). Types other than 79 are acoustic estimates.
* **Demo** (`stories/nmu_m1_directing_demo.json`, "NMU M4R DIRECTING DEMO", codes M4R-1…10): Rock's own entrance with
  the belt, aisle + FOLLOW, apron cut + 2122, promo with cues 87/86/79, Austin's music + MIX + CROWD, reaction TURN,
  stage `tron` + walk, aisle, climb-in, walk-up, face-off (cue 81), Stunner (MOVE hold, cues 85/87), ANIM(1, −9, hold,
  delay 85), release at 140, wide CAM, cue 82, corner walk (180, 90, −180), cue 77, `taunt`. Rock never named again.
  No set match result.
* **check.py:** no scene wait in the demo; camera-cut repositions exempt from jump checks (≤ 2 frames); BELT model call
  expected only on screen; the MOVE pair exempt from the spacing check from 120 frames before the MOVE. `host_test.c`:
  a stand-in for 0x2F5A. 23/23 pass. Release `nmu-directing-m4r`, commit `b266aa3`. **Tested in the game (2026-12-18): see M4 Revision 2 above.**

**Milestone 4 (2026-12-17), add-on 0.4.0.** The user tested M3.1 in the game: "Sonuç gayet başarılı" (sound balance
verified). M4 asked for moves in cutscenes, synchronized two-man moves, knockdowns, staying down, getting up, belts
(carried, raised) and objects if feasible; emotional reactions explicitly not now.
* **How scene animation works (SOURCE):** `show_scene_cast` writes `scene_cast_values` (0x80104CD8) each frame just
  before the stage hook; `start_actor_animation` restarts a changed value at frame 0; `pose_and_light_scene_actor`
  plays `actor_animation_file`'s file, looping (lifted.cpp:74443, 177615–177727). Values 0x2DD9–0x4C02 are played as
  that file, so every match animation file is reachable. −9 = table 0x800F62C0 by the end pose of +0x302 (ROM data).
  The scene passes the driver flags = anim_change low byte (2: settle over 5 frames, no keep-place).
* **New blocks** after `5B000000`: ANIM `7E000C00` (who, file − 10000 / −9 / 0 release, end 1 hold / 0 loop, delay
  0–600), MOVE `7E000D00` (attacker, receiver, two files, end), BELT `7E000E00` (who, belt 0–8 / −1).
  Add-on externs (relocations in `syms/dump.toml`): `func_80012130` (animation driver; the main mod patches it to the
  native driver, so the call lands there), `func_800E609C` (actor_animation_file), `func_80025C98` (set_belt_model).
  Still 2 hooks and 1 import.
* **No teleport:** at a change the add-on runs the driver on the new file's frame 0 itself (in the stage hook, before
  the draw) and moves the record's place so the bones (0x805254A0 + slot × 0xB24, +124 i, world x/z +0x54/+0x5C) stay;
  a lying-to-lying change also keeps the facing (tested both rotation signs). MOVE tests both pair conventions at frame 0
  (shared origin as `native_test/src/main.cpp` paired(); receiver 73.5 in front facing back) and keeps the one with the
  bodies apart.
* **Files (value = file − 10000):** Stunner 4318/4319, Rock Bottom 4330/4331, clothesline 3381/3383, suplex 3235/3237,
  punch 5044, hit 5031, kick 6867, get-up 2153/2158 (`native_test/tools/export.py:20`). Chokeslam: move 1520 known,
  files unknown (ROM move records).
* **Belts:** `scene_men_costumes` bits 8–12 = belt + 1, plus `set_belt_model(a, a, belt)` when his model is ready;
  the belt hangs on body node 3 (the entrances' carried belt). Belt 0 probably the WWF title; 1–8 unknown. **Raised /
  in-hand belt and objects deferred to M4.1** (re-parenting to the hand node; item_flags objects need a loaded pool,
  `attach_part_mesh_from_pool` has no guard; known kinds 7 mic, 28 drink; chair unknown).
* **Demo** (non-canon, Rock vs Austin): Rock with BELT 0 promos, Austin's music + MIX/CROWD and walk, face-off,
  MOVE Stunner (hold), Austin released, Rock gets up (2153, hold, release), TURNs, game's wide shot. Plus
  `stories/nmu_m4_crowd_test.json`: cues 69–88 one per bubble with the loop at 24, to classify R30.
* **Static checks** (`tools/check.py`): rule R34/R35 (no actor or place step for an animated wrestler), every
  ANIM/MOVE/BELT once at the right frame, body centroid ≤ 13 units a frame, MOVE bodies 73.5 apart at the start, the
  held receiver still, belt bits and call, both pair conventions × both facing handednesses (host test inputs P/H/K).
  Release `nmu-directing-m4`. **Tested in the game (2026-12-18): the commands worked; see M4 Revision above.**

**Milestone 3.1 (2026-12-17), add-on 0.3.1.** The M3 recording's "booing" over Austin's theme is the scene wait's crowd
reaction: every `{"wait": n}` (effect 3) calls `play_crowd_cue(0x4F)` each frame while it waits (lifted.cpp:137305),
and the demo had `{"wait": 40}` right after his MUSIC. A wrestler step's own wait (`{"who": X, "do": "stand", "wait": n}`)
plays nothing. New blocks after a `5B000000` step, acted on once like MUSIC: CROWD `7E000A00` (cue 69–88, level 0–128,
delay 0–600 frames; `play_crowd_cue`, then `set_sound_volume` on the cue's handle, 0x80076280 + 4 × sound) and MIX
`7E000B00` (music −1 / 0 / 1–256 on the song handle 0x80043620, set by start_music and by the main mod's
media_play_sound; crowd loop −1 / 0 / 1–128 on 0x800484E4). Each level is set once per new handle (so a fade is never
overridden; `play_song_mod_copy` sets no level after a song's start); MUSIC −1 ends the music level; the scene's end
gives the loop the game's level (0x800484F2). The demo: MIX 160 / 48 and CROWD 79 / 80 / 100 frames at Austin's music,
silent holds until the face-off, MIX −1 / 0 after the fade. Static checks model CROWD and MIX on a sound channel model.
Release `nmu-directing-m3-1`. **Verified in the game (2026-12-17, user report).** Unknown: which cue is a cheer or a boo (the ROM's table),
whether a level above 128 distorts, whether a theme script resets a channel's volume.

**Milestone 3 (2026-12-17), add-on 0.3.0.** The user tested M2 in the game (walks, turns, camera moves, follow: natural,
no problems; recording not analysed, on the user's word) and asked for M3 (entrance and broadcast). New block MUSIC
`7E000900` (who 0–3 / −1, fade frames) after a no-op step (`5B000000`, effect 11). Start: the wrestler's entrance song
(`func_8000AAF4`, the main mod's patch) as `scene_song` (`0x80133C88`, played each frame by `play_scene_music`); a
folder theme file instead plays through the exe's `recomp_arcade_entrance_media(id, 1, 1)` (sound only), started one
frame after `scene_song = 0` so the main mod's `music_off` cannot cut it. Stop: `func_80017C64(0, frames, 0)` plus the
player's stop over the same frames. Each MUSIC acts once, the frame after its step ran (`music_seen`). The scene's fade
out (seq 0x2E) or a new set-up stops a theme the add-on started. One import (`*`), still two hooks. Not supported:
volume, a seamless stage→ramp→ring walk (separate sets, ramp geometry unknown: TV cuts instead), custom cameras inside
the game's own entrance. Untested: ring entrance animation 1. Demo (non-canon): Vince's own entrance, ring promo with
fade, Austin's music interrupt, reaction TURN, stage `tron` + walk, ring walk-up, face-off with fade. Static checks add
the MUSIC call sequence and timing (with and without a theme file) and model entrances (seq 0x2B) and place cuts.
Release `nmu-directing-m3`. **Tested in the game with good results (user's report and audio recording, 2026-12-17):**
entrances, the promo interruption and the scene transitions work; Vince's entrance song played on in the ring until
MUSIC faded it; Austin's song (the game's, no folder theme) carried across the cuts and faded. The only request: the
sound balance (M3.1). The stage set's limits beyond its marks were not measured (z −500 … −660 used, no problem seen).

**Milestone 2 (2026-12-17), add-on 0.2.0.** **Verified in the game (user's report, 2026-12-17).** The user skipped the M1.2b test and asked for M2 (roadmap step 2):
walks, turns, camera moves. New blocks (same `raw` word format): WALK `7E0004nn` (nn points x y z, then facing), TURN
`7E000500`, GLIDE `7E000600` (after a CAM), ORBIT `7E000700`, FOLLOW `7E000800`; facing 1000–1003 = toward slot 0–3.
* Walks use the game's own walk command (`"do": "walk"/"run"`, `"wait": true`, fallback mark M → M+1). Each frame the
  add-on writes the walker's target (`0x8015C890`) as a "carrot" 256 units ahead along a facing it steers itself (the
  game's own step aims at the plain average of facing and way to go: wrong by 180° across 0); it vetoes the game's
  "arrived" state until its own last point and facing; within one step of the last point it puts him on it (the game's
  last step can stop a unit short for good). After the walk, standing steps on mark M+1 keep him where he is (LIVE).
* Camera moves re-write the main mod's custom shot (`story_cam_cut` writes) each frame until the next camera command.
* Checks: `test/host_test.c` simulates the add-on frame by frame against ports of `walk_scene_actor_to_target`,
  `wait_scene_command` and `run_scene_commands`, in both orders of wrestler update vs. commands (order not known);
  `check.py` adds frame checks (walk ends, no jump or backward step, 100-unit spacing, camera without jumps, heads below
  the bubble, a walking wrestler in the custom shot). Demo: two wrestlers, codes M2-1…M2-END. Release `nmu-directing-m2`.
  Open: parallel walks (not supported), raised paths (untested).

**M1.2b (2026-12-17), story only.** The user's M1.2 test: positions, facings and shots much better. Two faults, both
in the demo's choreography, fixed in the JSON alone (add-on unchanged, not rebuilt): Vince was placed with `mic` and
stayed in it through waits and the end bubble (the compiler resets only the previous speaker, and only from mic/talk);
bubbles (top ~27 % of the screen) covered heads. The user wants every production rule in Turkish in one file:
[directing/NMU_DIRECTING_REFERENCE.md](directing/NMU_DIRECTING_REFERENCE.md). All talk with the user is in Turkish
from now on. M1.2b not yet seen in the game.

**Milestone 1.2 (2026-12-17) replaces M1.1.** The user's M1.1 test: the hooks ran (log: "0 hook(s) left to the live
recompiler"), but every custom shot was a close-up of legs. Causes (source): the scene lens is 33° high, 4:3 (picture
0.59 × distance high, 0.79 × wide; M1.1 assumed 2.5× wider from a wrong comment in `mod/src/tron.c`), and the camera's
x mirrors the marks' x (`frame_scene_shot`). M1.2: `take_shot` negates x, so CAM uses POS's coordinates; wrestler
≈ 180 units tall; demo opens and closes on the game's own wide; its match has no scripted result (the user: no forced
results in production stories without approval). Release `nmu-directing-m1-2`. A few seconds of garbled picture
appeared in the M1.1 run's entrance after the scene; cause not found, not seen in M1.

**Milestone 1.1 (2026-12-17) replaced M1.** The user's M1 recording and log: the add-on loaded ("Loading mod
nmu_directing") but its 3 hooks went to the live recompiler and never ran, because 0.87.0's converted scene functions
call `func_8010CE9C` / `func_8010DE5C` directly and neither has a compiled place in `lifted_changed.inc`
`lift_hook_places` (the same failure `tools/lift/lift.py` records for 0.79.0). **Rule for every later step: hook only a
function place listed in `lift_hook_places`** (`check.py --nrm` enforces it). M1.1 hooks `func_80106AB0` entry (puts
back changed marks) and `func_8010DD38` entry (writes directed places into the scene marks the next commands use, and
takes CAM shots); new demo layout with 106+ units between wrestlers. Release `nmu-directing-m1-1`. Not yet seen in the
game.

**Milestone 1 (roadmap step 1) was built (2026-12-16)** in `nmu-lab/directing/`: `src/nmu_directing.c` (M1 hooked ovl_b
`func_8010CE9C` entry + return and `func_8010DE5C` entry; POS / FACE / CAM blocks as `raw` words `7E00cc00` + values
`7C00dddd` / `7D00dddd`), `build.sh`, the demo story, the `.bat` files, `tools/check.py` (static checks, including the
add-on's code on a model of the interpreter) and `.github/workflows/nmu-directing.yml` (pre-release `nmu-directing-m1`).
Branch `claude/peaceful-einstein-p3z5tg`, based on the Phase 2 branch. **Next: the user's in-game test (TEST_PLAN
§9.0 row 1), then step 2 on the user's go-ahead.** If the add-on does not load, read `NoMercyRecompiled.log` for the
loader's line on the two hooked functions (`CannotBeHooked` / `InvalidHook` would mean the port registers them as not
hookable).

**Earlier plan for step 1 (kept for reference):**
1. Write the add-on (priorities 1–3).
   * Hooks: `run_scene_commands` `0x8010D29C`, `put_scene_slot_on_mark` `0x8010CE9C`, frame hook `func_800012B0`.
   * Commands travel as JSON `raw` steps, each placed before an ordinary fallback step.
   * Design the word format, and check statically that the words do nothing in the game and in the main mod.
2. Build and package it in GitHub Actions: the mod tool from source, then zig, then the `.nrm`, plus a `.bat` that
   copies it into the game's `mods` folder (find that folder first: portable or `%LOCALAPPDATA%`).
3. Write one test story (TEST_PLAN §9.0 row 1).
4. The Follow-up Lab is **not** a prerequisite. F02 and F03–F05 matter before step 3; the rest are optional.

## Known gaps to keep in mind

* The developer's rig notes (`data\storyscenes\…`) are not public: names of animations and shots are second-hand.
* Only IDs 18–21 and 24 play different animations per character (snapshot 1); the rest are one file for everyone.
* The snapshot path reaches the game as an ANSI string (`getenv`); unusual characters in the lab path may fail.
* An unexplained bubble freeze happened once in upstream QA (2026-11-01).
* `storyc.py` normally reads two generated, git-ignored headers; `phase2/tools/storylib.py` substitutes the
  committed roster JSON and no extra arenas (documented there).

## Contact points in the documentation

* Quick start: [README.md](README.md); Phase 2: [phase2/README.md](phase2/README.md)
* Full report and roadmap: [RESEARCH_REPORT.md](RESEARCH_REPORT.md)
* Everything still open: [PROJECT_STATUS.md](PROJECT_STATUS.md) and [TEST_PLAN.md](TEST_PLAN.md)

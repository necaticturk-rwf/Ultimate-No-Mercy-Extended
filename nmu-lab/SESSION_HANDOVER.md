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
* **Labs (Tasks 2–4):** 78 stories, 496 test codes, all from `phase2/tools/labgen.py`. Edit the generator, never
  the JSON; `labgen.py --check` in CI catches stale files. `labs/manifest.json` maps codes to TEST_PLAN IDs.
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
| RAM snapshot switches | `exe/WWFNoMercyRecomp/src/main/main.cpp:1531-1560` (`WCW_QUIT_AFTER`), `crash_report.cpp:466-468` (`WCW_QA_STATE` → `<x>.rdram.bin`), `152-167` (`dump_memory`) |
| Crash / freeze snapshots | `crash_report.cpp:253-264` (`crash_reports\<kind>_<time>_rdram.bin`), folder per `arcade_host.cpp:26-31` |
| QA stories / scenarios | `qa/stories_test/`, `qa/scenarios/story_*.json`, `qa.ps1` |
| Phase 2 toolkit | `nmu-lab/phase2/` (see its README) |

Line numbers are for `7d2809d` (identical at `e070b87`).

## What to do next

1. Get the review of both pull requests (Phase 1 #1 and the Phase 2 PR).
2. The user runs the first session (START HERE.txt §4): the snapshot, then LAB A01–A03. They send back the
   `reports` folder and the results CSV (a PR comment attachment).
3. Read the report: put the real tables into the references (ANIMATION §1, CAMERA §3, LOCATION marks), change tags
   where the results settle them (e.g. H1 for the laugh), and keep `SOURCE VERIFIED` / `IN-GAME VERIFIED` apart.
4. With the snapshot's camera table, plan T-CAM-06 (only shot IDs the table lists); with the marks, T-LOC-03.
5. Then the remaining labs, and Phase 3 (compiler extensions) on a new branch.

## Known gaps to keep in mind

* The developer's rig notes (`data\storyscenes\…`) are not public: names of animations and shots are second-hand.
* Animation IDs may play different animations per character: the labs test three character types.
* The snapshot path reaches the game as an ANSI string (`getenv`); unusual characters in the lab path may fail.
* An unexplained bubble freeze happened once in upstream QA (2026-11-01).
* `storyc.py` normally reads two generated, git-ignored headers; `phase2/tools/storylib.py` substitutes the
  committed roster JSON and no extra arenas (documented there).

## Contact points in the documentation

* Quick start: [README.md](README.md); Phase 2: [phase2/README.md](phase2/README.md)
* Full report and roadmap: [RESEARCH_REPORT.md](RESEARCH_REPORT.md)
* Everything still open: [PROJECT_STATUS.md](PROJECT_STATUS.md) and [TEST_PLAN.md](TEST_PLAN.md)

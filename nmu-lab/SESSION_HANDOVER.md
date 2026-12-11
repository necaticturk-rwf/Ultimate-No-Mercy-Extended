# Session Handover — NMU Cutscene Lab

For the next person or AI session continuing this work.

## Where things are

| Item | Value |
|---|---|
| Repository | `necaticturk-rwf/Ultimate-No-Mercy-Extended` (fork of `shadynightinteractive/ultimate-no-mercy`) |
| Branch | `nmu/cutscene-lab-research` |
| Base | `e070b87` (= upstream v0.87.0 `7d2809d` + `importer-research/`) |
| Research files | `nmu-lab/` only; nothing else was changed |
| Upstream state on 2026-12-11 | `main` = tag `v0.87.0` = `7d2809d`; nothing newer |

To check upstream again:

```bash
git ls-remote https://github.com/shadynightinteractive/ultimate-no-mercy
```

## Rules this project follows

1. Phase 1 was research only. Later phases may change the **mod** (`mod/src`, `mod/recomp`) and the **compilers**
   (`mod/gen/storyc.py` + `exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp`, which must stay byte-identical).
   Do not edit the decompiled game (`exe/WWFNoMercyRecomp/src/game/lifted.cpp`).
2. Never invent IDs. Cite a table or a test for every number.
3. Tag every finding: SOURCE VERIFIED, DOCUMENTED, REQUIRES IN-GAME TEST, NOT SUPPORTED or UNKNOWN.
4. Never claim an in-game result without a recording.
5. Do not brute-force opcodes. Dump tables first (TEST_PLAN §0).
6. No redistributed game assets.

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
| RAM snapshot in QA | `exe/WWFNoMercyRecomp/src/main/crash_report.cpp:467` (`WCW_QA_STATE` → `state.rdram.bin`) |
| QA stories / scenarios | `qa/stories_test/`, `qa/scenarios/story_*.json`, `qa.ps1` |

Line numbers are for `7d2809d` (identical at `e070b87`).

## What to do next

1. Get the review of this pull request.
2. Run **TEST_PLAN §1** (snapshot dumps) and **T-ANI-03** (laugh / Vince McMahon). Put the dumped tables into the
   references as new sections, changing tags where results settle them.
3. Run T-ANI-02 and the camera survey.
4. Then start Phase 3 (compiler extensions) on a new branch from this one, per the roadmap.

## Known gaps to keep in mind

* The developer's rig notes (`data\storyscenes\…`) are not public: names of animations and shots are second-hand.
* Animation IDs may play different animations per character: test on three character types.
* Opcodes `0x80`, `0x90`, `0xA0` change story save state.
* An unexplained bubble freeze happened once in upstream QA (2026-11-01).

## Contact points in the documentation

* Quick start: [README.md](README.md)
* Full report and roadmap: [RESEARCH_REPORT.md](RESEARCH_REPORT.md)
* Everything still open: [PROJECT_STATUS.md](PROJECT_STATUS.md) and [TEST_PLAN.md](TEST_PLAN.md)

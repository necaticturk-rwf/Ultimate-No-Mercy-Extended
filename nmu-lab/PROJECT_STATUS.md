# Project Status — NMU Cutscene Lab

**As of:** 2026-12-11 \
**Phase:** 2 (Verification Toolkit) — **built and statically validated, awaiting review and the first in-game
test session** \
**Branches:** `nmu/cutscene-lab-research` (Phase 1, base `e070b87` = upstream v0.87.0 `7d2809d` + importer
research) and `nmu/cutscene-lab-phase2` (Phase 2, based on the Phase 1 branch)

## Phase overview

| Phase | Goal | Status |
|---|---|---|
| 1 — Engine research | Document the cutscene engine from source; classify every finding | **Done**, in review ([PR #1](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/1)) |
| 2 — Verification | Tools and test stories that settle the open questions in the game (TEST_PLAN) | **Toolkit done, statically validated.** In-game session: **not run yet** |
| 3 — Compiler extensions | Expose engine features the JSON cannot reach | Not started (waits for Phase 2 results) |
| 4 — Props and environments | Held objects; Commissioner's Office | Not started |
| 5 — Director Mode | Scenes without matches | Not started |

The roadmap with priorities is in [RESEARCH_REPORT.md §7](RESEARCH_REPORT.md#7-prioritized-development-roadmap).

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
| IN-GAME (not done) | Everything visual: no shot, animation, spot, door, walk, effect or experiment has been seen in the game. No real snapshot exists yet. All Phase 1 tags stay as they were until results come back |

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

## Open questions (highest value first) and the Phase 2 test that answers each

| # | Question | Phase 2 |
|---|---|---|
| 1 | Why does `laugh` look like a collapse on Vince McMahon? | Snapshot report §6 (entry 14 per actor) + LAB A01–A03 |
| 2 | What do the 61 animation entries hold (relative or absolute, held object)? | Snapshot report §1 |
| 3 | What are the 31 unnamed animations? | LAB A10–A39 |
| 4 | What camera moves exist, and which glide? | Snapshot report §2 + LAB C02, C04 … C14 |
| 5 | Where are the marks? | Snapshot report §3 + LAB L01–L07 |
| 6 | Does F6 work during scenes? | LAB C15 |
| 7 | What do raw places 9–15 show? | LAB X01–X07 |
| 8 | What do effects 5, 6, 9 and 10 look like (and backstage)? | LAB X08–X13 |

## Risks

* Phase 1 risks: [RESEARCH_REPORT.md §6](RESEARCH_REPORT.md#6-risks).
* Phase 2: the snapshot path is passed to the game as a narrow (ANSI) string; a lab folder with unusual characters
  could fail (the `.bat` says so and suggests a plain path). The experimental hall-effect stories X11–X13 may crash
  the game (they are run last; a crash costs only that story).

## Decisions needed from the NMU team

| Decision | Options | Recommendation |
|---|---|---|
| Review the Phase 2 pull request | Approve / request changes | Review the toolkit, then run the first session |
| First in-game session | Snapshot + laugh (about 20 minutes) | Do this first: it settles questions 1, 2, 4, 5 |
| Which set becomes the Commissioner's Office | Hall (doors, facing spots) / locker room (8 spots) | Decide after LAB L01–L07 and the snapshot's marks |
| Art policy | NMU-original low-poly art | Required: no redistributed game assets |
| Director Mode scope | v1 playlist without editing (Path 3) / full editor (Path 4) | v1 first |
| Upstream relationship | Keep NMU changes as small, separate files and hooks | Recommended, to merge future upstream releases |

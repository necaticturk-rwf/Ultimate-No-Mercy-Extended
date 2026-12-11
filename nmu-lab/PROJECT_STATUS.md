# Project Status — NMU Cutscene Lab

**As of:** 2026-12-11 \
**Phase:** 1 (Engine Research) — **complete, awaiting review** \
**Branch:** `nmu/cutscene-lab-research` (base `e070b87`, which is upstream v0.87.0 `7d2809d` + importer research)

## Phase overview

| Phase | Goal | Status |
|---|---|---|
| 1 — Engine research | Document the cutscene engine from source; classify every finding | **Done** (this directory) |
| 2 — Verification | Settle open questions in the game (TEST_PLAN) | Not started |
| 3 — Compiler extensions | Expose engine features the JSON cannot reach | Not started |
| 4 — Props and environments | Held objects; Commissioner's Office | Not started |
| 5 — Director Mode | Scenes without matches | Not started |

The roadmap with priorities is in [RESEARCH_REPORT.md §7](RESEARCH_REPORT.md#7-prioritized-development-roadmap).

## Phase 1 deliverables

| Deliverable | Status |
|---|---|
| README.md | Done |
| RESEARCH_REPORT.md (with roadmap) | Done |
| CAMERA_REFERENCE.md | Done |
| ANIMATION_REFERENCE.md | Done |
| LOCATION_REFERENCE.md | Done |
| INTERACTION_REFERENCE.md | Done |
| EFFECTS_REFERENCE.md | Done |
| RAW_COMMAND_REFERENCE.md | Done |
| ENGINE_LIMITATIONS.md | Done |
| CUSTOM_ENVIRONMENTS_FEASIBILITY.md | Done |
| DIRECTOR_MODE_FEASIBILITY.md | Done |
| TEST_PLAN.md | Done |
| PROJECT_STATUS.md | Done |
| SESSION_HANDOVER.md | Done |

## Constraints honoured

| Constraint | How |
|---|---|
| Do not modify the game engine | No file outside `nmu-lab/` was changed |
| Keep the original game source untouched | `lifted.cpp`, `mod/`, `exe/` read only |
| Do not modify `main` or overwrite previous work | Work is on `nmu/cutscene-lab-research` only |
| Do not invent IDs or capabilities | Every ID comes from a cited table; unnamed and unknown items are listed as such |
| Do not claim in-game tests | None run; repository test results are tagged DOCUMENTED |
| Do not brute-force opcodes | The opcode list comes from the interpreter's dispatch; test ranges stay inside what the compiler accepts |
| Check upstream first | Done: no version newer than 0.87.0 exists (RESEARCH_REPORT §2) |

## Finding counts by tag (approximate, across the references)

| Tag | Typical content |
|---|---|
| SOURCE VERIFIED | Opcodes, wait rules, data paths, table addresses, limits, belts / objects chain, camera mechanics |
| DOCUMENTED | Animation names, shot meanings, place set numbers, F6 camera, QA results |
| REQUIRES IN-GAME TEST | How effects, transitions, raw places, unnamed animations and shots look; the laugh issue |
| NOT SUPPORTED | Paired animations, >4 actors, light colour, camera shake, arbitrary music, new stage IDs ≥ 25 |
| UNKNOWN | ROM table contents, 31 animation IDs, 43 marks, facing units, Director Mode integration effort |

## Open questions (highest value first)

| # | Question | Where answered |
|---|---|---|
| 1 | Why does `laugh` look like a collapse on Vince McMahon? | T-ANI-03 |
| 2 | What do the 61 animation entries hold (relative or absolute, held object)? | T-ANI-01 |
| 3 | What are the 31 unnamed animations? | T-ANI-02 |
| 4 | What camera moves exist, and which glide? | T-CAM-01 |
| 5 | Where are the marks? | T-LOC-01 |
| 6 | Does F6 work during scenes? | T-CAM-04 |
| 7 | What do raw places 9–15 show? | T-LOC-02 |
| 8 | What do effects 5, 6, 9 and 10 look like backstage? | T-FX-01 |

## Risks

See [RESEARCH_REPORT.md §6](RESEARCH_REPORT.md#6-risks). The largest: per-character animation differences, and
unknown ROM table contents. Both are addressed by Phase 2's first session.

## Decisions needed from the NMU team

| Decision | Options | Recommendation |
|---|---|---|
| Start Phase 2? | Yes / later | Yes: one QA session answers questions 1, 2, 4 and 5 |
| Who runs in-game tests | NMU (Windows + ROM) / a developer with the QA harness | Whoever has `qa.ps1` working: the snapshots need it |
| Which set becomes the Commissioner's Office | Hall (doors, facing spots) / locker room (8 spots) | Decide after T-LOC-01 shows the marks |
| Art policy | NMU-original low-poly art | Required: no redistributed game assets |
| Director Mode scope | v1 playlist without editing (Path 3) / full editor (Path 4) | v1 first |
| Upstream relationship | Keep NMU changes as small, separate files and hooks | Recommended, to merge future upstream releases |

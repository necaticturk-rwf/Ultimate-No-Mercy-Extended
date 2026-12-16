# NMU Cutscene Lab — Engine Research and Verification

Research archive for **NMU Cutscene Lab**, the No Mercy Universe project that expands what Ultimate No Mercy's
**existing Story Mode JSON system** can do in the game for weekly shows and PPV segments.

The target capabilities:

* new environments;
* imported gameplay animations and wrestling moves;
* synchronized interactions;
* custom cameras, positions and paths;
* belts and props;
* audio, lighting and effects.

There will be no standalone studio, editor or separate application, and existing stories stay compatible. The roadmap
is in [RESEARCH_REPORT.md §7](RESEARCH_REPORT.md#7-prioritized-development-roadmap).

Phase 1 is **research only**. Nothing in the game, the mod, the compilers or the tools was changed. Every file in
this directory (outside `phase2/`) is documentation.

**Phase 2** (`phase2/`, branch `nmu/cutscene-lab-phase2`) adds a Windows **verification toolkit** built on this
research: a memory snapshot tool that needs no game change, and 78 test stories (Camera, Animation, Location and
Interaction, Experimental labs) with results forms, packaged as ZIP downloads by GitHub Actions. It is
statically validated against the game's 0.87.0 story compilers. Start with [phase2/README.md](phase2/README.md).

**Snapshot 1** (2026-12-15) is the first in-game result. The snapshot tool worked with the distributed 0.87.0
program and read every scene table: [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md). It retired most of the Phase 2
labs. The tests still needed are the 10 stories of the **Follow-up Lab** (TEST_PLAN §9).

## Baseline

| Item | Value |
|---|---|
| Repository | `necaticturk-rwf/Ultimate-No-Mercy-Extended` (a GitHub fork of `shadynightinteractive/ultimate-no-mercy`) |
| Research branch | `nmu/cutscene-lab-research`, branched from `e070b87` |
| Upstream release analysed | **v0.87.0** = upstream tag `v0.87.0` = commit `7d2809d` (2026-11-29) |
| Previous upstream release | v0.86.0 = tag `v0.86.0` = commit `f419672` (2026-11-26, first public source release) |
| Fork-only commit | `e070b87` (2026-12-07): adds `importer-research/` only. It does not touch the scene engine |
| Newer upstream versions | **None.** On 2026-12-11 the upstream `main` was still `7d2809d` (`git ls-remote`) |

Line numbers in these documents refer to `7d2809d`. The files cited are identical at `e070b87`.

## Classification legend

Each finding carries exactly one of these tags:

| Tag | Meaning |
|---|---|
| **[SOURCE VERIFIED]** | Read directly in code in this repository: the decompiled game (`exe/WWFNoMercyRecomp/src/game/lifted.cpp`), the mod (`mod/src`, `mod/recomp`), or the two story compilers. The behaviour follows from that code. **No in-game test was run.** |
| **[DOCUMENTED]** | Stated in the repository's own notes or guides, usually from the original developer's test rig or QA runs, which this research could not re-run. It was not confirmed independently from code. |
| **[REQUIRES IN-GAME TEST]** | The code mechanism is known, but the visible result depends on ROM data that is not in the repository, or on rendering. Somebody has to look at it in the game. |
| **[NOT SUPPORTED]** | The code shows that the current command set cannot do it. It would need engine or mod changes. |
| **[UNKNOWN]** | No evidence either way. |
| **[SNAPSHOT 1]** | *(added after Phase 2)* A value read from the running game's memory by the user's first snapshot (2026-12-15). In-game data, but **not** a visual check: how it looks stays REQUIRES IN-GAME TEST. |

**Nothing in this phase was tested in-game.** The container used for the research had no ROM, no Windows build and no
game. Test results quoted from the repository are the original developer's, and they are marked [DOCUMENTED].

## Files

| File | Contents |
|---|---|
| [SNAPSHOT_1_FINDINGS.md](SNAPSHOT_1_FINDINGS.md) | **The runtime tables from snapshot 1**: animation values, the laugh explanation, 37 unused camera moves, all 99 marks, stage and victory tables |
| [directing/README.md](directing/README.md) | **Milestone 1 add-on (NMU Directing)**: install, in-game test, the exact POS / FACE / CAM command reference |
| [EXTERNAL_RESEARCH.md](EXTERNAL_RESEARCH.md) | **Community projects** (AkiMods, aki_n64_decomp, VPW Studio, Marty Monero's move format, …): what is reusable for Story Mode, ranked, with licences |
| [RESEARCH_REPORT.md](RESEARCH_REPORT.md) | Executive summary, upstream check, architecture, findings by area, opportunities, **prioritized roadmap** |
| [CAMERA_REFERENCE.md](CAMERA_REFERENCE.md) | Camera op, every known shot ID by place, targeting, glides and cuts, free camera, custom coordinates |
| [ANIMATION_REFERENCE.md](ANIMATION_REFERENCE.md) | Scene animation IDs 0–60, the resolution pipeline, taunts, walking, the **laugh / Vince McMahon** issue |
| [LOCATION_REFERENCE.md](LOCATION_REFERENCE.md) | Places, stage IDs, marks (spots), doors, the mark table, how environments are loaded |
| [INTERACTION_REFERENCE.md](INTERACTION_REFERENCE.md) | Character limits, spawn, move and remove, synchronized actions, belts and props |
| [EFFECTS_REFERENCE.md](EFFECTS_REFERENCE.md) | Effect IDs 0–15, fades, lighting, music, sounds, Titantron video, dialogue-free sequences |
| [RAW_COMMAND_REFERENCE.md](RAW_COMMAND_REFERENCE.md) | The 4-byte scene command format, every opcode, wait rules, dangerous commands |
| [ENGINE_LIMITATIONS.md](ENGINE_LIMITATIONS.md) | Every hard and soft limit, with its source |
| [CUSTOM_ENVIRONMENTS_FEASIBILITY.md](CUSTOM_ENVIRONMENTS_FEASIBILITY.md) | New or modified sets; the Commissioner's Office |
| [DIRECTOR_MODE_FEASIBILITY.md](DIRECTOR_MODE_FEASIBILITY.md) | Scenes without matches, a standalone player, Director Mode |
| [TEST_PLAN.md](TEST_PLAN.md) | The in-game tests that settle the open questions, in priority order |
| [PROJECT_STATUS.md](PROJECT_STATUS.md) | Phase status, open questions, risks, decisions needed |
| [SESSION_HANDOVER.md](SESSION_HANDOVER.md) | How to continue this work in a new session |
| [phase2/README.md](phase2/README.md) | **Phase 2:** the verification toolkit (snapshot tool, labs, packages, static validation) |
| [phase2/windows/START HERE.txt](phase2/windows/START%20HERE.txt) | Phase 2: the Windows instructions the tester reads |

## Headline findings

1. The scene engine is the **original game's** Story Mode interpreter (`run_scene_commands`, N64 `0x8010D29C`),
   unchanged by the mod. The mod installs custom scripts over the game's tables and adds hooks around it.
   **[SOURCE VERIFIED]**
2. The story system did not change between 0.86.0 and 0.87.0 except for AI-prompt and voice data, two Survivor
   Series / Royal Rumble hooks, and a card caption. Everything here applies to 0.87.0. **[SOURCE VERIFIED]**
3. The engine can do several things the JSON format does not expose, among them direct loading of other
   venues' stage sets (raw place 9–15), multi-waypoint walks, championship belts carried in a scene, objects held
   per animation, locked (non-tracking) camera shots and auto-closing speech bubbles. Entrance-effect cues 5, 6
   and 10 are reachable only as bare numbers (`"effect": 5`) with no documented meaning. **[SOURCE VERIFIED]
   mechanism, [REQUIRES IN-GAME TEST] for how they look.**
4. **Arbitrary camera coordinates already work.** `story_cam_cut` (`mod/src/story.c:748`) puts the scene camera at
   any eye and look-at point. It is used today for the Titantron and announce-table shots, but story JSON cannot
   give it coordinates. **[SOURCE VERIFIED]**
5. Scene animations 0–60 resolve through a 61-entry ROM table (`0x8012588C`). Values below 292 are entries in
   **each wrestler's own moveset table**, so one ID can play different animations on different characters. This
   is the most likely mechanism behind the **laugh → collapse on Vince McMahon** report. The table's contents are
   not in the repository. **[SOURCE VERIFIED] mechanism, [REQUIRES IN-GAME TEST] cause.**
6. Every story node must have a match (compiler rule), but the engine already plays scene scripts after
   ordinary matches outside Story Mode (victory scenes). A Director Mode that plays scenes without matches looks
   feasible as **mod-side** work. **[SOURCE VERIFIED] evidence, [UNKNOWN] effort.**
7. A new Commissioner's Office is most realistic as a **re-dressed existing backstage set**, using the same
   table-redirection technique the mod already uses for arena entrance close-ups. A brand-new stage ID is much
   harder. **[SOURCE VERIFIED] precedent, [REQUIRES IN-GAME TEST] for the backstage indices.**

## Missing evidence

The repository repeatedly cites `data\storyscenes\SCENES.md`, `data\storyscenes\shots\*` and `data\storyup\*`.
These hold the original developer's rig evidence (the animation names, the camera-shot survey). They are **not in
the public source**. That is why animation names and shot meanings are [DOCUMENTED] here, not [SOURCE VERIFIED].

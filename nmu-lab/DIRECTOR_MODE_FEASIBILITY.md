# Director Mode: Feasibility

Can Ultimate No Mercy 0.87.0 play cutscenes **without matches**, as a standalone cutscene player or an in-game
"Director Mode" for producing weekly shows and PPV segments? Tags: see [README.md](README.md#classification-legend).

> **Scope note (2026-12-15).** NMU clarified the objective: extend the existing Story Mode JSON system itself.
> * **No** standalone player, editor or separate Director Mode application. Paths 4 and 5 below, and Path 3 as a
>   separate front-end mode, are **out of scope**.
> * What remains useful is Path 1, used today, plus one optional Story Mode enhancement: a story node that plays its
>   scene **without a match** (RESEARCH_REPORT §7, Phase 8).
>
> The analysis below stays as research.

## 1. Today's production path

NMU currently builds segments as custom stories: a node's `scene` plays before its match, a branch's scene after it.
Every node must have a match (`storyc.py:1058`). **[SOURCE VERIFIED]** So every segment drags a match (entrances,
the match itself, results) behind it, or has to be cut out in editing.

## 2. What the engine itself requires

| Question | Finding | Source | Tag |
|---|---|---|---|
| Is the scene interpreter tied to matches? | No. `run_scene_commands(position)` runs from any script position; `play_scene_script` drives it as front-end sequences `0x29`–`0x2E`. | `lifted.cpp:134800`, `138392-138397` | SOURCE VERIFIED |
| Does the engine play scenes outside Story Mode? | **Yes.** After an ordinary match (not a demo, venue < 10, match flags without `0x14000`), `pick_victory_scene` looks the human winner's Superstar up in a 6-entry table (`0x80125988`: Superstar, scene, song) and starts sequence `0x2D`, which runs that scene's commands. | `lifted.cpp:134246-134253`, `138474-138583` | SOURCE VERIFIED |
| Where does a scene's cast come from? | Sequence `0x29` takes four men from the text cast names (`0x800BD900`), which `fill_cast_names` fills from the story scene's parts when a story node runs. | `lifted.cpp:88027-88095`, `138392` header | SOURCE VERIFIED |
| What ends a scene? | Sequence `0x2E` fades out and sets the story phase (`0x80097ED6`). | `lifted.cpp:138392` header | SOURCE VERIFIED |
| Which overlay must be loaded? | ovl_b (intro, attract, entrances, scenes), started by `start_scene_overlay`, which also installs the scene camera table. | `lifted.cpp:114679-114694` | SOURCE VERIFIED |
| Can a Story Mode node skip its match? | Not established. | — | UNKNOWN |

Conclusion: **matches are a requirement of the story format and the Story Mode flow, not of the scene engine.**

## 3. Paths to Director Mode

### Path 1 — Stories with throw-away matches (no code)

Chain nodes; end each match at once with a mid-match trigger (`{ "when": "time 0:01", "do": "end", "winner": … }`;
`mod/stories/README.md:191-207`). Edit the matches out of the recording.

| Aspect | Assessment |
|---|---|
| Engine / mod changes | None |
| Remaining cost | Entrances, the match start and the results screens still play between scenes |
| Tag | DOCUMENTED (triggers work); whether `time 0:01` ends a match before it visibly starts: REQUIRES IN-GAME TEST |
| Use | Immediately, as a workaround |

### Path 2 — Victory-scene hijack (small mod change, limited)

Install a story's scripts into ovl_b and point an entry of the victory-scene table at a custom scene, so it plays
after an exhibition match.

| Aspect | Assessment |
|---|---|
| Changes | Mod only (table writes, as story.c already does for scripts and animation entries) |
| Limits | Only after a match; the cast is the winner (and for one special entry, three men: `0x204A`, `lifted.cpp:12084`); table has 6 entries |
| Tag | SOURCE VERIFIED mechanism, REQUIRES IN-GAME TEST |
| Use | A proof that scenes run without Story Mode; not a production tool |

### Path 3 — A "Director" entry in the front end (recommended target)

A new row in the championship list (the mod already added "Custom Story" and "Versus" rows there; `mod/README.txt`
"Custom stories from a folder"; `mod/NOTES.md` "one player's Versus") that:

1. installs a pack (as `story_start` does, `mod/src/story.c:472`),
2. fills the four scene men / eight cast names directly from the pack (instead of a story node),
3. loads the story text bank (`load_story_text_bank` / the `story_scene_text` patch),
4. sets the venue for places 6 and 7,
5. enters sequence `0x29` at the chosen scene, and at `0x2E` returns to the list or plays the next scene.

| Aspect | Assessment |
|---|---|
| Engine changes | None in the interpreter. A mod-side front-end flow |
| Main risks | Overlay residency (ovl_a vs ovl_b), sequence hand-off, the story phase written at `0x2E`, save-data side effects |
| Precedent | story.c's install / restore (`story.c:346-420`); the QA driver that walks menus and runs stories by itself (`qa_story`, `mod/src/logic.c:143`, `669`) |
| Effort | Medium-high |
| Tag | SOURCE VERIFIED building blocks, UNKNOWN integration effort |

### Path 4 — A full Director Mode with editing and preview

Path 3 plus an in-game timeline: pick place, cast, marks, shots and timing, preview, and save to JSON. Needs a UI,
which the original developer's rules kept out of the story feature ("no 2D overlays for now",
`STORY_UPGRADE_TASK.md:25`). Long-term. **[UNKNOWN]** effort.

### Path 5 — A standalone cutscene player outside the game

Re-implementing the N64 renderer, models, animations and sets in another program. The game *is* the player: its
renderer is the recompiled game plus the native `arcade_view.cpp`. **Not realistic.** **[NOT SUPPORTED]**

## 4. Supporting features a Director Mode needs

| Feature | Status today | Work | Tag |
|---|---|---|---|
| Scenes without a match | Path 3 | Mod | UNKNOWN effort |
| Timed (auto) speech bubbles | Engine supports `0x30` with a frame count | Compiler option | SOURCE VERIFIED |
| Locked camera shots | Engine supports mask 0 | Compiler option | SOURCE VERIFIED |
| Custom camera coordinates | `story_cam_cut` exists | New scene op + compiler | SOURCE VERIFIED |
| Waypoint walks | Engine supports them | Compiler option | SOURCE VERIFIED |
| Belts in scenes | Engine supports them | Compiler option (cast part +0xA) | SOURCE VERIFIED |
| Held objects | Engine supports them per animation | Mod redirect of free animation entries | SOURCE VERIFIED |
| Silent holds (no crowd cue) | Possible with non-effect waits | Compiler option | SOURCE VERIFIED |
| Custom sets | Option A in CUSTOM_ENVIRONMENTS_FEASIBILITY | Mod + art | REQUIRES IN-GAME TEST |
| Free camera for B-roll | F6 (live only) | None | DOCUMENTED |
| More than 4 actors | Engine limit | — | NOT SUPPORTED |

## 5. Recommendation

1. Use **Path 1** now for production.
2. Prototype **Path 2** only as a cheap proof, if Path 3 looks risky after the Phase 2 tests.
3. Target **Path 3** as "Director Mode v1": scenes straight from a pack, chosen from a list, no match.
4. Add the compiler-only features of §4 first: they help Path 1 immediately and Path 3 later.

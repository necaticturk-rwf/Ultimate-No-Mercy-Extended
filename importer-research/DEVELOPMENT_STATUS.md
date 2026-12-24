# Development status — Ultimate No Mercy Extended

## Hulkamania 64 Beta 2 selective catalog (2026-12-13)

The current status of all importer work is kept in [`project-memory/`](../project-memory/DEVELOPMENT_STATUS.md).
The Hulkamania 64 - Beta 2 Release findings are in [hulkamania-beta2/ROM_ANALYSIS.md](hulkamania-beta2/ROM_ANALYSIS.md).

- Catalog of 82 named wrestlers and 16 arenas: Source verified.
- Installation: Blocked on Expansion Pak hook code.

## Saturday Night roster importer

The roster branch starts at `edb0ffa`. The shared adapter validated 76 source records and processed all 58 named
entries from the authorized USA v1.0 ROM. The standalone Windows GUI scanned the stock 0.87.0 installation and
completed a bulk import with 48 wrestlers, 8 managers and 2 valets. The source's 16 Edit slots and 2 dummy records
were filtered out. The original Pillman ID and pilot CLI remain available.

The run validated 232 source costumes, their mesh, texture and palette references, 232 rendered portraits, 58 movement
packages and 58 entrance themes. Seven source records use the same outfit in all four slots. The match list preserved
438 of 439 occupied source special slots. Arn Anderson's special-marked Spinebuster in slot 102 was omitted because
that grapple slot has no stock target equivalent. There were 4,435 primary slots with identical
motion, 3,014 with source animation and 26 with a compatible target-engine move. Another 3,005 derived slots were
resolved. Of these primary slots, 48 play from the match list and need a different stock-packed representation in Edit Mode.

The stock layout omits 455 occupied entries across eight source slots. Ricky Steamboat has one unmatched derived
slot (36). Ability fields 31–34 and 43 are recorded per wrestler when nonzero. Pillman's sole missing ability value,
`0x0101` in field 43, is Sid Vicious's source ID. Missy Hyatt has two target pack/unpack adjustments. No roster entry
failed asset creation. These limits produce partial conversion status for all 58 entries.

The unmodified Windows 0.87.0 game, run headlessly under Wine, registered all 58 imports alongside its normal roster
and 56 WM2000 folder wrestlers. Its loader recognized all 58 themes. A commented user `select_pages.json` kept its existing
bytes and was backed up. A second import preserved active configuration, saves, stories and a manually relocated Pillman
folder, including a `wrestler.override.json` that the game read at restart.

In-game runs reached Singles, Tag, Triple Threat, Arcade Royal Rumble, Survivor elimination and a Custom Story world-title
match with imported characters. The representative roster was Sting, Ric Flair, Vader, Great Muta, Abdullah the Butcher and
Brian Pillman. Match telemetry recorded their selected costumes, active moves and CPU slots. Edit Mode loaded Pillman's folder
model. In-editor save/reload and a separate Battle Royal preset remain unverified. See the [standalone importer guide](../docs/SATURDAY_NIGHT.md).

## Standalone Windows pilot

Authorized access to the stated private release gave the exact Saturday Night USA v1.0 ROM. The ROM's boot and
file-info routines confirmed a single 12,361-boundary table with 12,360 ranges. A bounded run of the source loader
produced four distinct Pillman descriptors using this revision's relocated roster. See the
[0.87.0 folder compatibility and standalone commands](../docs/SATURDAY_NIGHT.md).

The authorized No Mercy USA Rev 1 input matched the archived SHA-1 after normalization. The Windows x64 tool
assembled the four descriptors and portraits and wrote a stock-compatible wrestler folder. The selected source
ROM and the target's own pack/unpack routines preserved 135 occupied primary slots, all ten special markings,
and the mapped ability values. The converter also placed 51 derived variants. The manifest identifies eight
occupied source slots outside the stock target layout and source ability field 43 pending a compatible mapping.

The release ZIP checksum matched the official 0.87.0 download. Its unmodified Windows EXE loaded the generated
folder in headless Singles, Tag and Arcade Royal Rumble tests, including all four models in a Tag match with the legal WM2000 roster
installed. In match memory slot 123 held Tornado DDT's target move 4000 with the special bit in all four players.
Two raw descriptor bytes per costume differ between the Windows and research interpreters. Both offsets are outside
the fields copied to the target descriptor. The earlier branch status below records the first session.

## Historical preview work

- Verified upstream tag `v0.87.0` at `7d2809d550102165414fc67d18c741c4822b5d3b`. The four importer blob IDs below match.
  `feature/saturday-night-pillman` starts there and carries the research-only fork commit `e070b87`.
- Checked the archived reports against each other. Slot 31 is source ID `0x0503` with moves/abilities files 986 and 985.
  The 143 occupied slots have 106 animation candidates, 23 name-only candidates and 14 unresolved slots.
  The 149 empty/sentinel slots bring the total to 292. The comparison records all four looks and both changed animation file IDs.
  These checks used the archived metadata. The previous ROM experiments were preserved.
- `ri_saturdaynight.cpp` adds the exact version profile's preview. It validates the primary table, roster, four look pointers
  and both observed address windows. Dummy and edit records are excluded. The 67–74 block is recorded separately until
  its runtime roles are confirmed. The startup preview uses the existing first-run record and never enters the wrestler
  folder placement step. The reserved string ID is `saturday_night_usa_1_0_0503_brian_pillman`.
- The shared WM unpacker runs with a two-million-instruction limit and strict KSEG0 bounds for the pilot. The target
  diagnostic uses No Mercy Rev 1's packing lists, the upstream WM grapple slot remapping, move-record type and continuation,
  and verifies the three flags fit the target bit width. Name-only candidates remain diagnostic. Neither the decoder
  nor any candidate count has been confirmed with the actual ROM in this environment.
- Synthetic cases cover missing, misplaced and corrupt inputs, table and memory bounds, decompression, instruction limits,
  fingerprint rejection, byte-order normalization, repeat preview and untouched sample user files. The hosted workflow
  runs these tests on Windows x64. The private packaging path is described in [Windows CI](../docs/WINDOWS_CI.md).

### Local validation once the lawful inputs are available

1. In an isolated Windows game copy, put the exact patched Saturday Night ROM and No Mercy USA Rev 1 in `roms\`.
   The startup log and `content\firstrun.json` report the result under `romimport.saturday_night_pilot`. The developer
   CLI also supports `ri_cli.exe saturday-night <roms-dir> <tools/romimport>` and prints the manifest as JSON.
2. Trace the matched source ROM's DMA and file-lookup paths to classify the table candidate at `0x03E0A1E0` and
   establish precedence over the primary table. The preview records eight words at that address and keeps the table
   unverified. Validate the Select and match images before reusing the WrestleMania 2000/Badd Blood capture machinery
   in `ri_models.cpp` and `ri_capture.cpp`. Use the source ID to capture each of the four attires and verify effective
   mesh, texture and palette file origins, the face, scale, hands and portrait. Retail slot 31 is Droz.
3. Resolve the remapped grapple slots, name-only candidates, unresolved slots and the changed files `0x2796` and
   `0x27C6`. Confirm move properties, finisher, taunts, abilities and target packing in the game, including any
   local move library entries. Once those gates pass, place the complete folder through the existing staging and
   `place_batch` pipeline with the reserved versioned ID. The `SATURDAY NIGHT` default page uses the full
   source-game name for matching and fits the existing 15-character page name limit.
4. Verify coexistence with retail WM2000, four attires in actual matches as player and CPU, Superstar Select, Edit Mode,
   save/reload, applicable modes, and import repetition with existing user edits. Keep bulk import gated until acceptance.

The real ROMs, match captures and upstream private build inputs were unavailable in the cloud. Model conversion, portrait,
final move/ability packing, runtime roster registration and game/save QA remain open. No Windows Actions run or game ZIP
has been produced for this branch.

## Original handoff (2026-12-07)

### Baseline and references
- https://github.com/shadynightinteractive/ultimate-no-mercy ; release tag `v0.87.0` (confirmed via GitHub release and file queries). Exact release build provenance still needs Codex verification. Prior investigation used `main`; critical source files also retrieved at `v0.87.0`.
- `exe/WWFNoMercyRecomp/src/romimport/`: `ri_roms.cpp` fingerprints, file tables, LZSS and patch detection; `ri_wmroster.cpp` records; `ri_wmimport.cpp` model conversion, per-wrestler fixes and rig captures; `ri_wmmoves.cpp` source unpacking, candidate mapping, legal target slots and packing; `ri_wmport.cpp`, `ri_wmmesh.cpp`, `ri_wmmedia.cpp` model/media support. Inspect the actual Badd Blood path as a related WM2000 hack adapter, plus `src/main/arcade_firstrun.cpp` (relative to exe/WWFNoMercyRecomp) for startup integration.
- At `v0.87.0`, fetched blob SHA IDs: `ri_roms.cpp` 747444ba6ea3fc2d4a8b5997539468c1cfa6144a; `ri_wmroster.cpp` 0223c6e3c8ef1f41a4e0af2000813a58b265e6ca; `ri_wmimport.cpp` 2294a061b9c4cefe9ac816ef6708b2be00a97653; `ri_wmmoves.cpp` a4906345df3c96339f7eb56f18b15dc9dcf133dc. Root LICENSE GPL-3.0 text verified at tag. These are blob identifiers, not a release commit hash.
- Existing adapters: WM2000 USA, Revenge USA, Badd Blood, NM Plus V3, Revenge Redux; do not regress. No Mercy USA Rev 1 is target ROM. Inspect actual first-run and patch prerequisites, do not assume all variants work.

### Saturday Night Remastered USA v1.0
- Exact big-endian ROM 67,108,864 bytes; SHA1 `da9f80bbc2179267538cc46fffc29fd3da2b2ec8`; SHA256 `53e9f548a364da34c311a1e74b0ca775325d70ef76e23f22f6b1b161fe56063d`.
- Primary table `0x03E00000`, 10,360 boundaries, 10,359 positive ranges, data base `0x144AA0`; candidate secondary table `0x03E0A1E0` is unresolved. Do not mistake the primary table for all effective runtime assets.
- 76 records at WM2000 RAM `0x800411B0`: 58 records with 200-byte moves and 30-byte abilities files (includes possible managers), 16 edit placeholders, 2 empty/dummy. Four readable looks per record. Main mapping RAM `0x80000400` -> ROM `0x1000`; extra bounded empirical window RAM `0x80400000` -> ROM `0x01EFE000` (0x8000 tested; actual DMA extent not established).
- Pilot Brian Pillman: slot 31, source ID 0x0503, moves 986, abilities 985. Source unpack routine 0x80004D0C executed by bounded developer interpreter. 292 slots/50 ability fields, 143 occupied: 106 unique exact-animation candidates, 23 name-only, 14 unresolved. 149 zero/sentinel. 184/186 referenced primary animation files same as retail WM2000; changed 0x2796 and 0x27C6. Names and animation matches are candidates, not validated target moves. Do not reuse retail Droz slot/captures; 21 of 36 bytes differ per costume. Need target legality, special slot remaps, flags and animation/move library packing; no target moveset generated.
- Rerun during handoff: probe output identical, source move IDs and instruction count matched. Archived three-ROM comparison not independently rerun during handoff. All graphics, ports, registration and Windows game tests remain open.

### Next gates recorded at handoff
1. Confirm exact baseline build and protect saves. Implement version-specific adapter and resolve runtime asset overrides. Real model/face/4 attires and portrait through hack-specific capture or validated builder. Use existing rig architecture rather than requiring user tools.
2. Finish validated moveset/AI conversion; register one independent Pillman variant, never overwrite native or custom IDs. No false success from placeholder assets.
3. One consolidated Windows preview; test selection, match, Edit Mode/save reload and all applicable modes. Only after acceptance enable bulk import and `roms/` scanning. Ensure re-import idempotence and preservation of user edits.
4. Generalize per-source adapters; target all AKI families and known hacks incrementally. No promise of arbitrary ROM compatibility. Unsupported hashes fail safely; structural checks plus known version profiles. New profiles need tests.

### Earlier Freem research
Legacy sources in `legacy-freem/` cover 98 VPW2 Freem records and four source look references per record, actual match capture of Misawa/Kawada, an experimental model conversion. The historical Alpha 04 model used one captured attire repeated, approximate layer composition, generated portrait and borrowed moveset. Subsequent user reported Misawa v2 appearance/moveset satisfactory, but it was not proven exact source moveset or generic auto-import. No older binary asset packs carried into this handoff. Keep separate from Saturday Night and do not reproduce the manual workflow as end-user requirement.

# Phase 2 mapping results (2026-12-24)

**Status:**
- **Implemented** (commit b779b19): `WM_HACK_MOVESET_V3` in `exe/WWFNoMercyRecomp/src/romimport/ri_wmmoves.cpp`.
- **Source verified**: real Saturday Night, ECW House Party and Hulkamania 64 ROMs, converted with the importer's own
  converter.
- **Not runtime-verified and not gameplay-verified.**
- **Off by default.** No import, polish or repair of the shipped importer uses it yet. Phase 3 turns it on, through
  the repair preview and for fresh imports.
- **Monday Night Raw is excluded** (`v3` requires Saturday Night, ECW or Hulkamania) until its ROM is verified.

Profile: Original ROM Accurate (fix bits 15 → 79). The Enhanced profile (31 → 95) gives the same Tier A and polish
results (REGRESSION_TEST_REPORT.md).

## What V3 changes

1. **Taunts (slots 227–235), Saturday Night and ECW.** This is the Hulkamania 2.0 order that the user accepted in game:
   - an identical No Mercy taunt first;
   - else the closest No Mercy taunt by motion (`taunt_motion_similarity`), a different one for each source taunt of the
     same wrestler;
   - a closest taunt below **TAUNT_FLOOR = 75** is not taken. The source animation stays, on the closest carrier, and the
     row is marked for review.
   - Hulkamania keeps its 2.0 result unchanged.
2. **Carriers of source animations** (all slots except the entrance slots 224–226). The rank order:
   1. the earlier carrier if it is identical: an exact match never changes;
   2. an identical stock move the old ranking missed;
   3. the earlier carrier if any of its derived steps are identical;
   4. otherwise, among stock moves whose submission bit equals the source's: the same name, then a shared technique word,
      then more identical derived steps, then closer motion. The earlier carrier keeps its place unless another is 10
      points closer.

   A weak candidate never replaces the earlier carrier. Weak means: no shared name or technique word, motion under 70, and
   no exactness gain. Every candidate still passes the existing record type, continuation, file and flag checks.
3. **Verified native reversal children** (342 → 16222 Arm Dragon Screw, 622 → 552) now apply to every source. Before,
   they applied to ECW only.
4. **Empty taunt or entrance slots**: closest candidates are reported (`review_candidates`, `"applied": false`).
   Nothing is filled.
5. The ECW report label for an own animation becomes `SOURCE_ANIMATION_ON_CARRIER`. The old label,
   `CHARACTER_AUTHENTIC_FALLBACK`, was misleading.

## Results per source (primary slots)

| | Saturday Night | ECW House Party | Hulkamania 64 Beta 2 |
| --- | ---: | ---: | ---: |
| Records converted | 58 | 64 | 81 (79 importable + 2 blocked by the model loader; Sherri fails as before) |
| A exact: before → after | 4,437 → **4,885** | 6,255 → 6,255 | 6,339 → **6,581** |
| of the gain: exact matches the old ranking missed (non-taunt) | 171 | 0 | 242 |
| of the gain: native exact taunts | 277 | 0 | 0 |
| B own animation on a carrier: before → after | 3,013 → 2,451 | 2,285 → 2,135 | 3,973 → 3,731 |
| C closest native: before → after | 0 → 114 (taunts) | 18 → 168 (+150 taunts) | 240 → 240 |
| D engine move | 26 | 26 | 29 |
| E unresolved: before → after | 454 → 454 | 501 → 501 | 716 → **691** |
| Carriers changed (B stays B) | 726 | 434 | 842 |
| of them in special (finisher-marked) slots | 46 | 35 | 47 |
| Median carrier similarity of the changed rows: before → after | 58 → 66 | 30 → 66 | 33 → 66 |
| Carriers with a submission bit different from the source's: before → after | 61 → 12 | 54 → 14 | 82 → 21 |
| Derived steps made exact | +9 | +7 | +51 (26 + the 25 Arm Dragon Screw children) |
| Exact rows lost | **0** | **0** | **0** |
| Derived exact rows moved to another byte-identical move (parent became exact) | 3 | 0 | 14 |

## Confidence of the remaining carriers (B rows, entrance excluded)

| Carrier confidence | Saturday Night | ECW House Party | Hulkamania |
| --- | ---: | ---: | ---: |
| same name (another animation of the same technique) | 693 | 828 | 1,038 |
| shared technique word | 920 | 693 | 1,118 |
| close motion (≥ 70) | 98 | 89 | 161 |
| low: no compatible stock move is close | 578 | 362 | 1,214 |

"Low" carriers are kept from the earlier build unless something better exists. They are only seen when the source
animation does not play. UNRESOLVED_MOVE_REVIEW.md lists the finisher-marked ones.

## Examples (most frequent changes, all sources)

| Count | Source move | Earlier | After |
| ---: | --- | --- | --- |
| 260 | Front kick | Austin Punch | Axe Kick 02 (carrier) |
| 137 | Chop | Austin Punch | Spinning Back Chop 02 (carrier) |
| 66 | Overhand punch 01 | Austin Punch | **Punch 01 (exact)** |
| 64 | Atomic drop | Back Side Slam | Dudley Atomic Drop (carrier) |
| 64 | Stomp | Austin Elbow Drop | **Stomp 01 (exact)** |
| 55 | Punch | Austin Punch | Punch 01 (carrier) |
| 36 | Traditional elbow drop | Austin Elbow Drop | **Elbow Drop 04 (exact)** |
| 32 | Sleeper hold | Lou Thesz Press Knuckle | **Sleeper Hold (exact)** |
| 24 | Super Piledriver | Brainbuster DDT | Tombstone Piledriver (carrier) |
| 19 | Jab | Austin Punch | Jab L 02 (carrier) |

Every changed row, with both moves, scores and the reason, is in `data/phase2_changes.csv` (3,040 rows).
`data/phase2_summary.json` holds the counts and the calibration.

## Per wrestler (primary slots, before → after)

### Saturday Night

| Wrestler | Stable ID | A before → after | B before → after | C before → after | E before → after |
|---|---|---|---|---|---|
| STING | saturday_night_usa_1_0_0001 | 76 → 84 | 55 → 46 | 0 → 1 | 0 → 0 |
| LEX LUGER | saturday_night_usa_1_0_0002 | 75 → 83 | 51 → 40 | 0 → 3 | 0 → 0 |
| HARLEY RACE | saturday_night_usa_1_0_0003 | 73 → 82 | 52 → 41 | 0 → 2 | 0 → 0 |
| T.FUJINAMI | saturday_night_usa_1_0_0004 | 76 → 86 | 51 → 40 | 0 → 1 | 0 → 0 |
| DUSTY RHODES | saturday_night_usa_1_0_0005 | 76 → 85 | 53 → 41 | 0 → 3 | 0 → 0 |
| SID VICIOUS | saturday_night_usa_1_0_0101 | 74 → 82 | 53 → 43 | 0 → 2 | 0 → 0 |
| MIKE ROTUNDA | saturday_night_usa_1_0_0102 | 76 → 84 | 51 → 41 | 0 → 2 | 0 → 0 |
| RIC FLAIR | saturday_night_usa_1_0_0103 | 74 → 83 | 50 → 40 | 0 → 1 | 0 → 0 |
| DR. DEATH | saturday_night_usa_1_0_0104 | 75 → 83 | 53 → 43 | 0 → 2 | 0 → 0 |
| RON SIMMONS | saturday_night_usa_1_0_0105 | 79 → 86 | 50 → 42 | 0 → 1 | 0 → 0 |
| BUTCH REED | saturday_night_usa_1_0_0106 | 75 → 82 | 52 → 44 | 0 → 1 | 0 → 0 |
| NIKITA KOLOFF | saturday_night_usa_1_0_0107 | 74 → 83 | 51 → 40 | 0 → 2 | 0 → 0 |
| PAUL ORNDORFF | saturday_night_usa_1_0_0108 | 74 → 84 | 52 → 40 | 0 → 2 | 0 → 0 |
| DAN SPIVEY | saturday_night_usa_1_0_0109 | 67 → 74 | 59 → 50 | 0 → 2 | 0 → 0 |
| LARRY ZBYSZCO | saturday_night_usa_1_0_010b | 73 → 76 | 53 → 47 | 0 → 3 | 0 → 0 |
| RICKY STEAMBOAT | saturday_night_usa_1_0_0201 | 82 → 90 | 49 → 39 | 0 → 2 | 0 → 0 |
| DUSTIN RHODES | saturday_night_usa_1_0_0202 | 72 → 77 | 54 → 46 | 0 → 3 | 0 → 0 |
| STEVEN REGAL | saturday_night_usa_1_0_0203 | 81 → 86 | 44 → 37 | 0 → 2 | 0 → 0 |
| RICK RUDE | saturday_night_usa_1_0_0204 | 81 → 88 | 48 → 38 | 0 → 3 | 0 → 0 |
| ARN ANDERSON | saturday_night_usa_1_0_0301 | 76 → 86 | 53 → 41 | 0 → 2 | 0 → 0 |
| TULLY BLANCHARD | saturday_night_usa_1_0_0302 | 77 → 83 | 53 → 44 | 0 → 3 | 0 → 0 |
| BARRY WINDHAM | saturday_night_usa_1_0_0303 | 77 → 85 | 54 → 44 | 0 → 2 | 0 → 0 |
| VADER | saturday_night_usa_1_0_0304 | 81 → 86 | 44 → 37 | 0 → 2 | 0 → 0 |
| BOOKER T | saturday_night_usa_1_0_0401 | 74 → 82 | 56 → 46 | 0 → 2 | 0 → 0 |
| STEVIE RAY | saturday_night_usa_1_0_0402 | 75 → 82 | 52 → 43 | 0 → 2 | 0 → 0 |
| MARCUS BAGWELL | saturday_night_usa_1_0_0403 | 76 → 86 | 59 → 47 | 0 → 2 | 0 → 0 |
| SCOTT STEINER | saturday_night_usa_1_0_0404 | 76 → 84 | 52 → 42 | 0 → 2 | 0 → 0 |
| RICK STEINER | saturday_night_usa_1_0_0405 | 75 → 84 | 50 → 39 | 0 → 2 | 0 → 0 |
| STAN HANSEN | saturday_night_usa_1_0_0406 | 76 → 81 | 48 → 37 | 0 → 6 | 0 → 0 |
| GREAT MUTA | saturday_night_usa_1_0_0502 | 80 → 91 | 55 → 42 | 0 → 2 | 0 → 0 |
| FLYIN' BRIAN | saturday_night_usa_1_0_0503_brian_pillman | 80 → 87 | 54 → 45 | 0 → 2 | 0 → 0 |
| STEVE AUSTIN | saturday_night_usa_1_0_0504 | 76 → 83 | 54 → 44 | 0 → 3 | 0 → 0 |
| ABDULLAH THE BUTCHER | saturday_night_usa_1_0_0505 | 71 → 76 | 49 → 42 | 0 → 2 | 0 → 0 |
| ANIMAL | saturday_night_usa_1_0_0506 | 75 → 84 | 52 → 42 | 0 → 1 | 0 → 0 |
| HAWK | saturday_night_usa_1_0_0507 | 75 → 83 | 52 → 43 | 0 → 1 | 0 → 0 |
| MICHAEL HAYES | saturday_night_usa_1_0_0601 | 72 → 82 | 56 → 45 | 0 → 1 | 0 → 0 |
| TERRY GORDY | saturday_night_usa_1_0_0602 | 79 → 87 | 49 → 38 | 0 → 3 | 0 → 0 |
| JIMMY GARVIN | saturday_night_usa_1_0_0603 | 73 → 83 | 56 → 45 | 0 → 1 | 0 → 0 |
| TERRY FUNK | saturday_night_usa_1_0_0701 | 79 → 88 | 49 → 38 | 0 → 2 | 0 → 0 |
| EDDIE GILBERT | saturday_night_usa_1_0_0702 | 78 → 86 | 49 → 40 | 0 → 1 | 0 → 0 |
| JOHNNY B.BADD | saturday_night_usa_1_0_0704 | 79 → 89 | 52 → 40 | 0 → 2 | 0 → 0 |
| BOBBY EATON | saturday_night_usa_1_0_0801 | 77 → 86 | 57 → 46 | 0 → 2 | 0 → 0 |
| STAN LANE | saturday_night_usa_1_0_0802 | 76 → 83 | 52 → 44 | 0 → 1 | 0 → 0 |
| RICKY MORTON | saturday_night_usa_1_0_0803 | 85 → 92 | 51 → 42 | 0 → 2 | 0 → 0 |
| ROBERT GIBSON | saturday_night_usa_1_0_0804 | 75 → 83 | 60 → 49 | 0 → 3 | 0 → 0 |
| KEVIN SULLIVAN | saturday_night_usa_1_0_0901 | 75 → 80 | 53 → 46 | 0 → 2 | 0 → 0 |
| CACTUS JACK | saturday_night_usa_1_0_0902 | 78 → 86 | 52 → 41 | 0 → 3 | 0 → 0 |
| BUDDY LANDEL | saturday_night_usa_1_0_0903 | 74 → 81 | 50 → 41 | 0 → 2 | 0 → 0 |
| THE ASSASSIN | saturday_night_usa_1_0_0904 | 80 → 87 | 50 → 42 | 0 → 1 | 0 → 0 |
| C.PARKER | saturday_night_usa_1_0_0905 | 72 → 80 | 56 → 46 | 0 → 2 | 0 → 0 |
| PAUL E. DANGEROUSLY | saturday_night_usa_1_0_0a01 | 81 → 88 | 47 → 39 | 0 → 1 | 0 → 0 |
| PAUL ELLERING | saturday_night_usa_1_0_0a02 | 73 → 82 | 57 → 46 | 0 → 2 | 0 → 0 |
| TEDDY LONG | saturday_night_usa_1_0_0a03 | 81 → 88 | 47 → 39 | 0 → 1 | 0 → 0 |
| GARY HART | saturday_night_usa_1_0_0a04 | 81 → 88 | 47 → 39 | 0 → 1 | 0 → 0 |
| MISSY HYATT | saturday_night_usa_1_0_0a05 | 80 → 87 | 56 → 46 | 0 → 3 | 0 → 0 |
| JIM CORNETTE | saturday_night_usa_1_0_0a06 | 81 → 88 | 47 → 39 | 0 → 1 | 0 → 0 |
| JJ DILLON | saturday_night_usa_1_0_0a07 | 81 → 88 | 47 → 39 | 0 → 1 | 0 → 0 |
| MADUSA MICELI | saturday_night_usa_1_0_0a08 | 74 → 82 | 55 → 45 | 0 → 2 | 0 → 0 |

### ECW House Party

| Wrestler | Stable ID | A before → after | B before → after | C before → after | E before → after |
|---|---|---|---|---|---|
| "Franchise" Shane Douglas | ecw_house_party_sk_1_2_0001 | 96 → 96 | 36 → 34 | 0 → 2 | 0 → 0 |
| Sandman | ecw_house_party_sk_1_2_0002 | 95 → 95 | 39 → 37 | 0 → 2 | 0 → 0 |
| Terry Funk | ecw_house_party_sk_1_2_0003 | 97 → 97 | 30 → 28 | 0 → 2 | 0 → 0 |
| Sandman '93 | ecw_house_party_sk_1_2_0004 | 97 → 97 | 34 → 32 | 0 → 2 | 0 → 0 |
| Tazmaniac '93 | ecw_house_party_sk_1_2_0005 | 92 → 92 | 34 → 33 | 0 → 1 | 0 → 0 |
| Little Guido | ecw_house_party_sk_1_2_0101 | 106 → 106 | 33 → 30 | 0 → 3 | 0 → 0 |
| Steve Corino | ecw_house_party_sk_1_2_0102 | 92 → 92 | 36 → 33 | 0 → 3 | 0 → 0 |
| Raven | ecw_house_party_sk_1_2_0103 | 90 → 90 | 40 → 38 | 0 → 2 | 0 → 0 |
| Stevie Richards | ecw_house_party_sk_1_2_0104 | 100 → 100 | 36 → 34 | 0 → 2 | 0 → 0 |
| Pitbull 1 | ecw_house_party_sk_1_2_0105 | 96 → 96 | 36 → 33 | 0 → 3 | 0 → 0 |
| Pitbull 2 | ecw_house_party_sk_1_2_0106 | 96 → 96 | 36 → 33 | 0 → 3 | 0 → 0 |
| 2 Cold Scorpio | ecw_house_party_sk_1_2_0107 | 100 → 100 | 37 → 35 | 2 → 4 | 0 → 0 |
| Psicosis | ecw_house_party_sk_1_2_0108 | 94 → 94 | 41 → 39 | 4 → 6 | 0 → 0 |
| Masato Tanaka | ecw_house_party_sk_1_2_0109 | 100 → 100 | 33 → 30 | 0 → 3 | 0 → 0 |
| Tracy Smothers | ecw_house_party_sk_1_2_010b | 106 → 106 | 26 → 25 | 0 → 1 | 0 → 0 |
| Jerry Lynn | ecw_house_party_sk_1_2_0201 | 89 → 89 | 47 → 42 | 2 → 7 | 0 → 0 |
| Tommy Dreamer | ecw_house_party_sk_1_2_0202 | 101 → 101 | 34 → 32 | 0 → 2 | 0 → 0 |
| Mike Awesome | ecw_house_party_sk_1_2_0203 | 95 → 95 | 39 → 36 | 2 → 5 | 0 → 0 |
| Yoshihiro Tajiri | ecw_house_party_sk_1_2_0204 | 99 → 99 | 39 → 36 | 0 → 3 | 0 → 0 |
| Lance Storm | ecw_house_party_sk_1_2_0301 | 95 → 95 | 41 → 38 | 0 → 3 | 0 → 0 |
| Justin Credible | ecw_house_party_sk_1_2_0302 | 107 → 107 | 29 → 28 | 0 → 1 | 0 → 0 |
| Chris Candido | ecw_house_party_sk_1_2_0303 | 102 → 102 | 33 → 31 | 0 → 2 | 0 → 0 |
| Sabu | ecw_house_party_sk_1_2_0304 | 105 → 105 | 32 → 30 | 0 → 2 | 0 → 0 |
| Balls Mahoney | ecw_house_party_sk_1_2_0401 | 93 → 93 | 35 → 33 | 0 → 2 | 0 → 0 |
| Axl Rotten | ecw_house_party_sk_1_2_0402 | 95 → 95 | 35 → 34 | 0 → 1 | 0 → 0 |
| Mikey Whipwreck | ecw_house_party_sk_1_2_0403 | 100 → 100 | 38 → 35 | 0 → 3 | 0 → 0 |
| New Jack | ecw_house_party_sk_1_2_0404 | 98 → 98 | 33 → 32 | 0 → 1 | 0 → 0 |
| Mustafa | ecw_house_party_sk_1_2_0405 | 95 → 95 | 35 → 34 | 0 → 1 | 0 → 0 |
| Rob Van Dam | ecw_house_party_sk_1_2_0406 | 93 → 93 | 46 → 39 | 0 → 7 | 0 → 0 |
| Tony Mamaluke | ecw_house_party_sk_1_2_0502 | 98 → 98 | 34 → 31 | 0 → 3 | 0 → 0 |
| Cactus Jack | ecw_house_party_sk_1_2_0503 | 101 → 101 | 28 → 25 | 0 → 3 | 0 → 0 |
| Super Crazy | ecw_house_party_sk_1_2_0504 | 107 → 107 | 32 → 30 | 0 → 2 | 0 → 0 |
| Rhino | ecw_house_party_sk_1_2_0505 | 87 → 87 | 40 → 39 | 0 → 1 | 0 → 0 |
| The Blue Meanie | ecw_house_party_sk_1_2_0506 | 98 → 98 | 31 → 29 | 0 → 2 | 0 → 0 |
| Super Nova | ecw_house_party_sk_1_2_0507 | 102 → 102 | 38 → 37 | 0 → 1 | 0 → 0 |
| D-Von Dudley | ecw_house_party_sk_1_2_0601 | 97 → 97 | 36 → 34 | 0 → 2 | 0 → 0 |
| Bubba Ray Dudley | ecw_house_party_sk_1_2_0602 | 99 → 99 | 35 → 33 | 0 → 2 | 0 → 0 |
| Spike Dudley | ecw_house_party_sk_1_2_0603 | 100 → 100 | 37 → 34 | 0 → 3 | 0 → 0 |
| Taz | ecw_house_party_sk_1_2_0701 | 92 → 92 | 36 → 33 | 0 → 3 | 0 → 0 |
| Rey Misterio Jr. | ecw_house_party_sk_1_2_0702 | 103 → 103 | 37 → 35 | 2 → 4 | 0 → 0 |
| Juventud Guerrera | ecw_house_party_sk_1_2_0704 | 105 → 105 | 35 → 33 | 0 → 2 | 0 → 0 |
| "Flyboy" Rocco Rock | ecw_house_party_sk_1_2_0801 | 98 → 98 | 35 → 34 | 0 → 1 | 0 → 0 |
| Johnny Grunge | ecw_house_party_sk_1_2_0802 | 89 → 89 | 41 → 40 | 0 → 1 | 0 → 0 |
| Perry Saturn | ecw_house_party_sk_1_2_0803 | 97 → 97 | 39 → 36 | 0 → 3 | 0 → 0 |
| John Kronus | ecw_house_party_sk_1_2_0804 | 96 → 96 | 38 → 35 | 2 → 5 | 0 → 0 |
| Tony Devito | ecw_house_party_sk_1_2_0901 | 97 → 97 | 36 → 33 | 0 → 3 | 0 → 0 |
| Spanish Angel | ecw_house_party_sk_1_2_0902 | 101 → 101 | 31 → 28 | 0 → 3 | 0 → 0 |
| J.T. Smith | ecw_house_party_sk_1_2_0903 | 99 → 99 | 34 → 32 | 0 → 2 | 0 → 0 |
| Dudley Dudley | ecw_house_party_sk_1_2_0904 | 102 → 102 | 32 → 30 | 0 → 2 | 0 → 0 |
| Big Dick Dudley | ecw_house_party_sk_1_2_0905 | 94 → 94 | 33 → 31 | 0 → 2 | 0 → 0 |
| HOS | ecw_house_party_sk_1_2_0a01 | 86 → 86 | 33 → 31 | 0 → 2 | 0 → 0 |
| Dawn Marie | ecw_house_party_sk_1_2_0a02 | 98 → 98 | 38 → 35 | 0 → 3 | 0 → 0 |
| Francine | ecw_house_party_sk_1_2_0a03 | 97 → 97 | 33 → 31 | 2 → 4 | 0 → 0 |
| Paul E. Dangerously | ecw_house_party_sk_1_2_0a04 | 104 → 104 | 33 → 30 | 0 → 3 | 0 → 0 |
| Bill Alfonso | ecw_house_party_sk_1_2_0a05 | 104 → 104 | 33 → 30 | 0 → 3 | 0 → 0 |
| Beulah McGillicutty | ecw_house_party_sk_1_2_0a06 | 102 → 102 | 32 → 30 | 0 → 2 | 0 → 0 |
| Jazz | ecw_house_party_sk_1_2_0a07 | 104 → 104 | 31 → 29 | 0 → 2 | 0 → 0 |
| Mikey Whipwreck '00 | ecw_house_party_sk_1_2_0a08 | 104 → 104 | 36 → 34 | 0 → 2 | 0 → 0 |
| Chris Hamrick | ecw_house_party_sk_1_2_0c01 | 93 → 93 | 42 → 39 | 0 → 3 | 0 → 0 |
| Julio Dinero | ecw_house_party_sk_1_2_0c02 | 98 → 98 | 39 → 35 | 0 → 4 | 0 → 0 |
| Eddy Guerrero | ecw_house_party_sk_1_2_0c03 | 93 → 93 | 45 → 43 | 0 → 2 | 0 → 0 |
| Dean Malenko | ecw_house_party_sk_1_2_0c04 | 91 → 91 | 41 → 39 | 2 → 4 | 0 → 0 |
| Al Snow | ecw_house_party_sk_1_2_0c05 | 98 → 98 | 34 → 32 | 0 → 2 | 0 → 0 |
| Brian Lee | ecw_house_party_sk_1_2_0c06 | 97 → 97 | 34 → 31 | 0 → 3 | 0 → 0 |

### Hulkamania 64 Beta 2

| Wrestler | Stable ID | A before → after | B before → after | C before → after | E before → after |
|---|---|---|---|---|---|
| THE ULTIMATE WARRIOR | hulkamania64_beta2_0001 | 74 → 77 | 45 → 42 | 6 → 6 | 0 → 0 |
| HULK HOGAN | hulkamania64_beta2_0002 | 64 → 67 | 54 → 51 | 7 → 7 | 0 → 0 |
| SGT. SLAUGHTER | hulkamania64_beta2_0003 | 68 → 72 | 51 → 47 | 6 → 6 | 0 → 0 |
| SID JUSTICE | hulkamania64_beta2_0004 | 82 → 84 | 47 → 45 | 3 → 3 | 0 → 0 |
| RIC FLAIR | hulkamania64_beta2_0005 | 78 → 80 | 42 → 40 | 7 → 7 | 0 → 0 |
| UNDERTAKER | hulkamania64_beta2_0101 | 78 → 81 | 45 → 42 | 4 → 4 | 0 → 0 |
| EARTHQUAKE | hulkamania64_beta2_0102 | 75 → 78 | 44 → 41 | 1 → 1 | 0 → 0 |
| TED DIBIASE | hulkamania64_beta2_0103 | 72 → 75 | 50 → 47 | 5 → 5 | 0 → 0 |
| IRWIN R. SCHYSTER | hulkamania64_beta2_0104 | 82 → 85 | 47 → 44 | 3 → 3 | 0 → 0 |
| ROAD WARRIOR HAWK | hulkamania64_beta2_0105 | 79 → 82 | 49 → 46 | 2 → 2 | 0 → 0 |
| hulkamania64_beta2_0106 | hulkamania64_beta2_0106 | 74 → 77 | 46 → 43 | 3 → 3 | 0 → 0 |
| ROWDY RODDY PIPER | hulkamania64_beta2_0107 | 70 → 73 | 52 → 49 | 6 → 6 | 0 → 0 |
| BRIAN KNOBBS | hulkamania64_beta2_0108 | 79 → 81 | 51 → 49 | 3 → 3 | 0 → 0 |
| JERRY SAGGS | hulkamania64_beta2_0109 | 83 → 86 | 48 → 45 | 3 → 3 | 0 → 0 |
| JIMMY HART | hulkamania64_beta2_010b | 74 → 78 | 49 → 45 | 1 → 1 | 0 → 0 |
| HACKSAW JIM DUGGAN | hulkamania64_beta2_0201 | 72 → 75 | 49 → 46 | 4 → 4 | 0 → 0 |
| BRUTUS BEEFCAKE | hulkamania64_beta2_0202 | 75 → 76 | 52 → 51 | 1 → 1 | 0 → 0 |
| JAKE THE SNAKE ROBERTS | hulkamania64_beta2_0203 | 74 → 78 | 48 → 44 | 4 → 4 | 0 → 0 |
| RICKY THE DRAGON STEAMBOAT | hulkamania64_beta2_0204 | 83 → 87 | 48 → 44 | 4 → 4 | 0 → 0 |
| BIG BOSSMAN | hulkamania64_beta2_0301 | 79 → 82 | 49 → 46 | 3 → 3 | 0 → 0 |
| AKEEM | hulkamania64_beta2_0302 | 77 → 80 | 52 → 49 | 3 → 3 | 0 → 0 |
| TYPHOON | hulkamania64_beta2_0303 | 79 → 82 | 44 → 41 | 1 → 1 | 0 → 0 |
| MACHO MAN RANDY SAVAGE | hulkamania64_beta2_0304 | 78 → 81 | 47 → 44 | 5 → 5 | 0 → 0 |
| RAVISHING RICK RUDE | hulkamania64_beta2_0401 | 86 → 90 | 42 → 38 | 3 → 3 | 0 → 0 |
| HONKY TONK MAN | hulkamania64_beta2_0402 | 73 → 76 | 54 → 51 | 3 → 3 | 0 → 0 |
| MR. PERFECT | hulkamania64_beta2_0403 | 73 → 76 | 51 → 48 | 5 → 5 | 0 → 0 |
| TULLY BLANCHARD | hulkamania64_beta2_0404 | 78 → 81 | 49 → 46 | 3 → 3 | 0 → 0 |
| ARN ANDERSON | hulkamania64_beta2_0405 | 78 → 84 | 51 → 45 | 3 → 3 | 0 → 0 |
| KOKO B. WARE | hulkamania64_beta2_0406 | 79 → 81 | 53 → 51 | 4 → 4 | 0 → 0 |
| THE IRON SHEIK | hulkamania64_beta2_0502 | 78 → 81 | 45 → 42 | 2 → 2 | 0 → 0 |
| BUSHWHACKER LUKE | hulkamania64_beta2_0503 | 71 → 73 | 55 → 53 | 4 → 4 | 0 → 0 |
| BUSHWHACKER BUTCH | hulkamania64_beta2_0504 | 71 → 74 | 56 → 53 | 4 → 4 | 0 → 0 |
| VIRGIL | hulkamania64_beta2_0505 | 82 → 84 | 50 → 48 | 4 → 4 | 0 → 0 |
| JIM NEIDHART | hulkamania64_beta2_0506 | 74 → 77 | 53 → 50 | 3 → 3 | 0 → 0 |
| BRET HART | hulkamania64_beta2_0507 | 77 → 81 | 54 → 50 | 3 → 3 | 0 → 0 |
| CRUSH | hulkamania64_beta2_0601 | 80 → 81 | 50 → 49 | 2 → 2 | 0 → 0 |
| AX | hulkamania64_beta2_0602 | 80 → 82 | 46 → 44 | 1 → 1 | 0 → 0 |
| SMASH | hulkamania64_beta2_0603 | 78 → 81 | 47 → 44 | 2 → 2 | 0 → 0 |
| HAKU | hulkamania64_beta2_0701 | 74 → 76 | 55 → 53 | 2 → 2 | 0 → 0 |
| DAVEY BOY SMITH | hulkamania64_beta2_0702 | 87 → 90 | 47 → 44 | 2 → 2 | 0 → 0 |
| ANDRE THE GIANT | hulkamania64_beta2_0704 | 68 → 72 | 48 → 44 | 4 → 4 | 0 → 0 |
| PAUL ROMA | hulkamania64_beta2_0801 | 78 → 82 | 59 → 55 | 3 → 3 | 0 → 0 |
| HERCULES | hulkamania64_beta2_0802 | 84 → 89 | 44 → 39 | 2 → 2 | 0 → 0 |
| SHAWN MICHAELS | hulkamania64_beta2_0803 | 88 → 92 | 51 → 47 | 2 → 2 | 0 → 0 |
| MARTY JANETTY | hulkamania64_beta2_0804 | 91 → 94 | 48 → 45 | 2 → 2 | 0 → 0 |
| BARBARIAN | hulkamania64_beta2_0901 | 86 → 87 | 47 → 46 | 2 → 2 | 0 → 0 |
| WARLORD | hulkamania64_beta2_0902 | 83 → 86 | 44 → 41 | 2 → 2 | 0 → 0 |
| RAZOR RAMON | hulkamania64_beta2_0903 | 84 → 86 | 43 → 41 | 5 → 5 | 0 → 0 |
| RICK STEINER | hulkamania64_beta2_0904 | 85 → 88 | 43 → 40 | 2 → 2 | 0 → 0 |
| SCOTT STEINER | hulkamania64_beta2_0905 | 84 → 87 | 46 → 43 | 2 → 2 | 0 → 0 |
| ZEUS | hulkamania64_beta2_0a01 | 83 → 86 | 44 → 41 | 2 → 2 | 0 → 0 |
| KAMALA | hulkamania64_beta2_0a02 | 79 → 82 | 45 → 42 | 1 → 1 | 0 → 0 |
| PAPA SHANGO | hulkamania64_beta2_0a03 | 77 → 78 | 47 → 46 | 3 → 3 | 0 → 0 |
| MR. FUJI | hulkamania64_beta2_0a04 | 81 → 85 | 47 → 43 | 1 → 1 | 0 → 0 |
| THE MOUNTIE | hulkamania64_beta2_0a05 | 78 → 82 | 53 → 49 | 2 → 2 | 0 → 0 |
| BOBBY HEENAN | hulkamania64_beta2_0a06 | 74 → 78 | 49 → 45 | 1 → 1 | 0 → 0 |
| GREG VALENTINE | hulkamania64_beta2_0a07 | 76 → 78 | 51 → 49 | 4 → 4 | 0 → 0 |
| OWEN HART | hulkamania64_beta2_0d01 | 82 → 85 | 52 → 49 | 3 → 3 | 0 → 0 |
| TEXAS TORNADO | hulkamania64_beta2_0d02 | 76 → 81 | 50 → 45 | 3 → 3 | 0 → 0 |
| TITO SANTANA | hulkamania64_beta2_0d03 | 86 → 91 | 50 → 45 | 3 → 3 | 0 → 0 |
| RICK MARTEL | hulkamania64_beta2_0d04 | 84 → 88 | 53 → 49 | 2 → 2 | 0 → 0 |
| BAD NEWS BROWN | hulkamania64_beta2_0d05 | 74 → 79 | 52 → 47 | 2 → 2 | 0 → 0 |
| DUSTY RHODES | hulkamania64_beta2_0d06 | 70 → 74 | 50 → 46 | 5 → 5 | 0 → 0 |
| DINO BRAVO | hulkamania64_beta2_0d07 | 84 → 87 | 46 → 43 | 1 → 1 | 0 → 0 |
| BAM BAM BIGELOW | hulkamania64_beta2_0d08 | 81 → 82 | 48 → 47 | 5 → 5 | 0 → 0 |
| PAUL ORNDORFF | hulkamania64_beta2_0d09 | 78 → 82 | 48 → 44 | 4 → 4 | 0 → 0 |
| JIMMY SNUKA | hulkamania64_beta2_0d0a | 70 → 71 | 55 → 54 | 6 → 6 | 0 → 0 |
| NIKOLAI VOLKOV | hulkamania64_beta2_0d0b | 74 → 78 | 51 → 47 | 2 → 2 | 0 → 0 |
| JIM BRUNZELL | hulkamania64_beta2_0d0c | 80 → 83 | 51 → 48 | 3 → 3 | 0 → 0 |
| hulkamania64_beta2_0d0d | hulkamania64_beta2_0d0d | 80 → 84 | 51 → 47 | 2 → 2 | 0 → 0 |
| MR.USA TONY ATLAS | hulkamania64_beta2_0d0e | 81 → 84 | 48 → 45 | 2 → 2 | 0 → 0 |
| ROCKY JOHNSON | hulkamania64_beta2_0d0f | 82 → 85 | 53 → 50 | 1 → 1 | 0 → 0 |
| HILLBILLY JIM | hulkamania64_beta2_0d10 | 76 → 78 | 44 → 42 | 1 → 1 | 0 → 0 |
| AFA | hulkamania64_beta2_0d11 | 84 → 84 | 51 → 51 | 1 → 1 | 0 → 0 |
| SIKA | hulkamania64_beta2_0d12 | 85 → 85 | 50 → 50 | 1 → 1 | 0 → 0 |
| ADRIAN ADONIS | hulkamania64_beta2_0d13 | 77 → 81 | 51 → 47 | 2 → 2 | 0 → 0 |
| JUNK YARD DOG | hulkamania64_beta2_0d14 | 79 → 82 | 48 → 45 | 3 → 3 | 0 → 0 |
| DON MURACO | hulkamania64_beta2_0d15 | 75 → 78 | 51 → 48 | 3 → 3 | 0 → 0 |
| COWBOY BOB ORTON | hulkamania64_beta2_0d16 | 77 → 79 | 46 → 44 | 4 → 4 | 0 → 0 |
| RON BASS | hulkamania64_beta2_0d17 | 77 → 80 | 48 → 45 | 4 → 4 | 0 → 0 |
| HARLEY RACE | hulkamania64_beta2_0d18 | 80 → 83 | 50 → 47 | 2 → 2 | 0 → 0 |

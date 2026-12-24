# Universal moveset audit (Phase 1, read-only, 2026-12-24)

**Scope:**
- every installable record of Saturday Night Remastered v1.0 (58), ECW House Party SK v1.2 (64) and Hulkamania 64 Beta 2 (79);
- converted from the real ROMs with the current importer, the Original ROM Accurate profile;
- Monday Night Raw (67) is **Blocked**: its ROM is not in the private repository (see SOURCE_ROM_AVAILABILITY.md).

**Status:**
- Source verified (real ROM, the importer's own converter).
- Not gameplay-verified.
- No user installation was read or changed.

## Method

- Saturday Night and ECW were imported into a temporary game folder (`importer::import_game`, all records).
- Hulkamania uses the 2.0 fresh import of all 79 records, from the code delivered as 2.0.1.
- Each record's `conversion.json` (the converter's slot report), `moves.json` and `moves/movex.json` were read by
  `tools/romimport/audit/moveset_audit.py`. The script writes one row per audited slot to `data/slots_<source>.csv`.
- Classes come from the converter's own decision (`ri_wmmoves.cpp`, `WmHackMoveConverter::convert`):

| Class | Converter value | Meaning |
| --- | --- | --- |
| **A_EXACT** | `identical_motion` | The source animation files are byte-identical to the No Mercy move's (both roles, the continuation block too), and the record type, continuation shape and non-slot flags agree. **Tier A**: keep. |
| **B_OWN_ON_CARRIER** | `source_animation` | No identical No Mercy motion. The source animation is copied as an own move and played on a stock carrier of the same record type and shape. **Tier B** if own animations run in game, otherwise the carrier is seen. |
| **C_CLOSEST** | `closest_native_motion` | A different No Mercy animation chosen by motion similarity: Hulkamania taunts and a few ECW near-twins. **Tier C**. |
| **D_ENGINE_MOVE** | `target_engine_move` | The source record has no animation pair (simple strikes). The No Mercy move is chosen by the converter's ranking: the WM→NM move table, then shared steps, then name. |
| **E_UNRESOLVED** | `unconverted` | No compatible target. The slot keeps a stock default or stays empty. |

"Primary" counts the moveset's own slots (including match-only primaries and unresolved ones). "Derived" counts the
variants the match makes from them, such as continuations and catches.

## Per source

| | Saturday Night | ECW House Party | Hulkamania 64 Beta 2 |
| --- | ---: | ---: | ---: |
| Records audited | 58 | 64 | 79 |
| Primary slots audited | 7,930 | 9,085 | 11,023 |
| A exact (kept) | 4,437 | 6,255 | 6,185 |
| B own animation on a carrier | 3,013 | 2,285 | 3,876 |
| C closest native | 0 | 18 | 235 |
| D engine move | 26 | 26 | 27 |
| E unresolved | 454 | 501 | 700 |
| of E: source slot has no No Mercy equivalent (structural) | 454 | 500 | 598 |
| of E: no compatible motion / derived child without a compatible record | 0 / 0 | 1 / 0 | 74 / 28 |
| Derived slots: A / B | 2,614 / 393 | 2,865 / 382 | 3,406 / 564 |
| In-match taunt slots (227–235): A / B / C / E | 131 / 391 / 0 / 0 | 409 / 167 / 0 / 0 | 444 / 0 / 235 / 32 |
| Taunt slots on "Angle 01" | **194** | 22 | 0 |
| Entrance slots (224–226): A / B / E | 12 / 162 / 0 | 29 / 163 / 0 | 9 / 192 / 36 |
| Special (finisher-marked) primary slots: A / B / other | 234 / 205 / 0 | 378 / 112 / 4 | 283 / 194 / 12 |

## What the numbers mean

1. **Exact matches are the majority.**
   - Exact matches are 56% (SN), 69% (ECW) and 56% (Hulkamania) of the primary slots.
   - Each is proven by identical animation bytes, not by a name.
   - Phase 2 does not change them (Tier A protection).
2. **No incorrect exact mapping was found.**
   - An A row is identical by construction: the converter checks the animation bytes before it writes `identical_motion`.
   - Whether some B rows could have had an identical No Mercy move that the ranking missed is checked in Phase 2. Every B row
     is re-ranked against all candidates by animation bytes before anything changes.
3. **The main risk is the carrier layer (B).**
   - 3,013 / 2,285 / 3,876 primary slots depend on own animations at runtime.
   - When those do not run, a generic carrier is seen. The top ones are Austin Punch, Stomp, Chyna Handspring Elbow,
     Elbow Drop 01, Doomsday Device and Super Back Drop, plus "Angle 01" for taunts.
   - The carrier is chosen as the *first* compatible stock move in the converter's ranking, not the closest motion. This is
     a real mapping weakness. See RUNTIME_CARRIER_INVESTIGATION.md.
4. **Taunts in Saturday Night and ECW still use the pre-2.0 path.**
   - The Hulkamania 2.0 native-taunt selection is gated to Hulkamania (`hulkamania && …` in `convert`).
   - Saturday Night puts 194 of its 522 taunt slots on "Angle 01". That is 37%, and explains the user's observation.
5. **Correctable unresolved moves:**
   - In Hulkamania, the continuation child of "Arm dragon screw" (source 342, record type 80) is unresolved in 28 derived
     slots, although the parent is exact in 25 of them. Saturday Night's verified native-child rule (342 → 16222) fixes the
     same case for one record.
   - 32 Hulkamania taunt slots and 36 entrance slots are empty (installed value 0).
   - See UNRESOLVED_MOVE_REVIEW.md.
6. **Structural unresolved rows** are source slots that No Mercy's moveset layout does not have: source slots 166, 167,
   169, 170, 171, 282, 283 and the whip special 102 when it cannot be placed. They are not move errors.
7. **D rows** (26/26/27) are all the source "Chop" in slots 172–173, mapped to No Mercy's "Chop 01": a weak strike with no animation pair in either record. Low risk; listed for completeness.

## Profiles

- Original ROM Accurate is audited here.
- Enhanced Wrestler Authenticity changes only documented polish items (Saturday Night: stance, signature moves, CPU picks,
  Edit Mode carriers for Sid and Cactus Jack; Monday Night Raw: the Typhoon avalanche).
- Those items keep their exact-match rows. Phase 2 applies the same Tier A protection to both profiles and never switches
  a user's profile.

## Machine-readable output

- `data/slots_saturday_night.csv`, `data/slots_ecw_house_party.csv`, `data/slots_hulkamania64.csv`: one row per audited
  slot. Columns: source, wrestler, stable ID, slot, slot group, source move and name, target move and name, installed value,
  special flag, class, similarity, converter selection.
- `data/audit_summary.json`: counts and carrier frequencies.
- `data/no_mercy_move_index.json`: the target move database (NO_MERCY_MOVE_DATABASE.md).

Slot groups such as `front_strong_grapple` are **Inferred** from the moves No Mercy's packer accepts in each slot.

## Per wrestler

### Saturday Night (58 records)

| Wrestler | Stable ID | A | B | C | D | E | Taunts A/B/C/E | "Angle 01" | Specials A/B/other |
|---|---|---:|---:|---:|---:|---:|---|---:|---|
| STING | saturday_night_usa_1_0_0001 | 76 | 55 | 0 | 0 | 8 | 3/6/0/0 | 4 | 2/2/0 |
| LEX LUGER | saturday_night_usa_1_0_0002 | 75 | 51 | 0 | 1 | 8 | 1/8/0/0 | 5 | 3/1/0 |
| HARLEY RACE | saturday_night_usa_1_0_0003 | 73 | 52 | 0 | 1 | 8 | 1/8/0/0 | 4 | 7/6/0 |
| T.FUJINAMI | saturday_night_usa_1_0_0004 | 76 | 51 | 0 | 1 | 8 | 1/8/0/0 | 5 | 9/5/0 |
| DUSTY RHODES | saturday_night_usa_1_0_0005 | 76 | 53 | 0 | 0 | 8 | 1/8/0/0 | 4 | 2/4/0 |
| SID VICIOUS | saturday_night_usa_1_0_0101 | 74 | 53 | 0 | 0 | 8 | 2/7/0/0 | 0 | 2/5/0 |
| MIKE ROTUNDA | saturday_night_usa_1_0_0102 | 76 | 51 | 0 | 1 | 8 | 2/7/0/0 | 4 | 3/2/0 |
| RIC FLAIR | saturday_night_usa_1_0_0103 | 74 | 50 | 0 | 1 | 8 | 4/5/0/0 | 0 | 5/1/0 |
| DR. DEATH | saturday_night_usa_1_0_0104 | 75 | 53 | 0 | 1 | 8 | 2/7/0/0 | 5 | 7/4/0 |
| RON SIMMONS | saturday_night_usa_1_0_0105 | 79 | 50 | 0 | 0 | 8 | 2/7/0/0 | 5 | 5/3/0 |
| BUTCH REED | saturday_night_usa_1_0_0106 | 75 | 52 | 0 | 0 | 8 | 2/7/0/0 | 5 | 2/4/0 |
| NIKITA KOLOFF | saturday_night_usa_1_0_0107 | 74 | 51 | 0 | 1 | 8 | 2/7/0/0 | 5 | 2/5/0 |
| PAUL ORNDORFF | saturday_night_usa_1_0_0108 | 74 | 52 | 0 | 1 | 8 | 2/7/0/0 | 5 | 7/5/0 |
| DAN SPIVEY | saturday_night_usa_1_0_0109 | 67 | 59 | 0 | 0 | 8 | 3/6/0/0 | 3 | 3/8/0 |
| LARRY ZBYSZCO | saturday_night_usa_1_0_010b | 73 | 53 | 0 | 1 | 7 | 4/5/0/0 | 2 | 2/4/0 |
| RICKY STEAMBOAT | saturday_night_usa_1_0_0201 | 82 | 49 | 0 | 1 | 8 | 3/6/0/0 | 1 | 9/2/0 |
| DUSTIN RHODES | saturday_night_usa_1_0_0202 | 72 | 54 | 0 | 1 | 8 | 3/6/0/0 | 3 | 1/4/0 |
| STEVEN REGAL | saturday_night_usa_1_0_0203 | 81 | 44 | 0 | 0 | 8 | 5/4/0/0 | 1 | 4/1/0 |
| RICK RUDE | saturday_night_usa_1_0_0204 | 81 | 48 | 0 | 0 | 8 | 2/7/0/0 | 4 | 1/3/0 |
| ARN ANDERSON | saturday_night_usa_1_0_0301 | 76 | 53 | 0 | 0 | 7 | 3/6/0/0 | 2 | 9/5/0 |
| TULLY BLANCHARD | saturday_night_usa_1_0_0302 | 77 | 53 | 0 | 0 | 8 | 3/6/0/0 | 3 | 10/2/0 |
| BARRY WINDHAM | saturday_night_usa_1_0_0303 | 77 | 54 | 0 | 1 | 8 | 3/6/0/0 | 4 | 2/7/0 |
| VADER | saturday_night_usa_1_0_0304 | 81 | 44 | 0 | 0 | 8 | 2/7/0/0 | 5 | 8/8/0 |
| BOOKER T | saturday_night_usa_1_0_0401 | 74 | 56 | 0 | 0 | 8 | 2/7/0/0 | 0 | 5/3/0 |
| STEVIE RAY | saturday_night_usa_1_0_0402 | 75 | 52 | 0 | 1 | 8 | 1/8/0/0 | 0 | 2/3/0 |
| MARCUS BAGWELL | saturday_night_usa_1_0_0403 | 76 | 59 | 0 | 1 | 8 | 1/8/0/0 | 5 | 0/2/0 |
| SCOTT STEINER | saturday_night_usa_1_0_0404 | 76 | 52 | 0 | 0 | 8 | 1/8/0/0 | 5 | 4/2/0 |
| RICK STEINER | saturday_night_usa_1_0_0405 | 75 | 50 | 0 | 0 | 8 | 1/8/0/0 | 3 | 1/4/0 |
| STAN HANSEN | saturday_night_usa_1_0_0406 | 76 | 48 | 0 | 0 | 8 | 1/8/0/0 | 5 | 5/1/0 |
| GREAT MUTA | saturday_night_usa_1_0_0502 | 80 | 55 | 0 | 0 | 8 | 1/8/0/0 | 5 | 6/9/0 |
| FLYIN' BRIAN | saturday_night_usa_1_0_0503_brian_pillman | 80 | 54 | 0 | 1 | 8 | 2/7/0/0 | 4 | 8/2/0 |
| STEVE AUSTIN | saturday_night_usa_1_0_0504 | 76 | 54 | 0 | 0 | 8 | 2/7/0/0 | 4 | 4/2/0 |
| ABDULLAH THE BUTCHER | saturday_night_usa_1_0_0505 | 71 | 49 | 0 | 1 | 8 | 5/4/0/0 | 1 | 4/4/0 |
| ANIMAL | saturday_night_usa_1_0_0506 | 75 | 52 | 0 | 1 | 8 | 1/8/0/0 | 5 | 3/2/0 |
| HAWK | saturday_night_usa_1_0_0507 | 75 | 52 | 0 | 1 | 8 | 1/8/0/0 | 5 | 5/0/0 |
| MICHAEL HAYES | saturday_night_usa_1_0_0601 | 72 | 56 | 0 | 1 | 8 | 4/5/0/0 | 2 | 2/3/0 |
| TERRY GORDY | saturday_night_usa_1_0_0602 | 79 | 49 | 0 | 1 | 8 | 2/7/0/0 | 4 | 2/5/0 |
| JIMMY GARVIN | saturday_night_usa_1_0_0603 | 73 | 56 | 0 | 0 | 8 | 2/7/0/0 | 4 | 5/7/0 |
| TERRY FUNK | saturday_night_usa_1_0_0701 | 79 | 49 | 0 | 1 | 8 | 1/8/0/0 | 5 | 4/3/0 |
| EDDIE GILBERT | saturday_night_usa_1_0_0702 | 78 | 49 | 0 | 0 | 8 | 3/6/0/0 | 0 | 3/3/0 |
| JOHNNY B.BADD | saturday_night_usa_1_0_0704 | 79 | 52 | 0 | 0 | 8 | 1/8/0/0 | 5 | 6/3/0 |
| BOBBY EATON | saturday_night_usa_1_0_0801 | 77 | 57 | 0 | 0 | 8 | 1/8/0/0 | 5 | 8/5/0 |
| STAN LANE | saturday_night_usa_1_0_0802 | 76 | 52 | 0 | 1 | 8 | 4/5/0/0 | 3 | 4/2/0 |
| RICKY MORTON | saturday_night_usa_1_0_0803 | 85 | 51 | 0 | 0 | 8 | 1/8/0/0 | 4 | 10/4/0 |
| ROBERT GIBSON | saturday_night_usa_1_0_0804 | 75 | 60 | 0 | 1 | 8 | 1/8/0/0 | 5 | 8/8/0 |
| KEVIN SULLIVAN | saturday_night_usa_1_0_0901 | 75 | 53 | 0 | 0 | 8 | 4/5/0/0 | 0 | 3/9/0 |
| CACTUS JACK | saturday_night_usa_1_0_0902 | 78 | 52 | 0 | 0 | 8 | 1/8/0/0 | 5 | 2/5/0 |
| BUDDY LANDEL | saturday_night_usa_1_0_0903 | 74 | 50 | 0 | 1 | 8 | 5/4/0/0 | 1 | 5/3/0 |
| THE ASSASSIN | saturday_night_usa_1_0_0904 | 80 | 50 | 0 | 0 | 7 | 4/5/0/0 | 3 | 7/4/0 |
| C.PARKER | saturday_night_usa_1_0_0905 | 72 | 56 | 0 | 0 | 7 | 2/7/0/0 | 3 | 0/5/0 |
| PAUL E. DANGEROUSLY | saturday_night_usa_1_0_0a01 | 81 | 47 | 0 | 0 | 7 | 3/6/0/0 | 3 | 0/1/0 |
| PAUL ELLERING | saturday_night_usa_1_0_0a02 | 73 | 57 | 0 | 0 | 8 | 2/7/0/0 | 5 | 1/3/0 |
| TEDDY LONG | saturday_night_usa_1_0_0a03 | 81 | 47 | 0 | 0 | 7 | 3/6/0/0 | 3 | 0/1/0 |
| GARY HART | saturday_night_usa_1_0_0a04 | 81 | 47 | 0 | 0 | 7 | 3/6/0/0 | 3 | 0/1/0 |
| MISSY HYATT | saturday_night_usa_1_0_0a05 | 80 | 56 | 0 | 1 | 8 | 1/8/0/0 | 0 | 6/2/0 |
| JIM CORNETTE | saturday_night_usa_1_0_0a06 | 81 | 47 | 0 | 0 | 7 | 3/6/0/0 | 3 | 0/1/0 |
| JJ DILLON | saturday_night_usa_1_0_0a07 | 81 | 47 | 0 | 0 | 7 | 3/6/0/0 | 3 | 0/1/0 |
| MADUSA MICELI | saturday_night_usa_1_0_0a08 | 74 | 55 | 0 | 1 | 7 | 2/7/0/0 | 4 | 6/1/0 |

### ECW House Party (64 records)

| Wrestler | Stable ID | A | B | C | D | E | Taunts A/B/C/E | "Angle 01" | Specials A/B/other |
|---|---|---:|---:|---:|---:|---:|---|---:|---|
| "Franchise" Shane Douglas | ecw_house_party_sk_1_2_0001 | 96 | 36 | 0 | 0 | 8 | 7/2/0/0 | 0 | 2/2/0 |
| Sandman | ecw_house_party_sk_1_2_0002 | 95 | 39 | 0 | 0 | 8 | 7/2/0/0 | 0 | 5/3/0 |
| Terry Funk | ecw_house_party_sk_1_2_0003 | 97 | 30 | 0 | 1 | 8 | 7/2/0/0 | 0 | 6/1/0 |
| Sandman '93 | ecw_house_party_sk_1_2_0004 | 97 | 34 | 0 | 0 | 8 | 7/2/0/0 | 0 | 5/2/0 |
| Tazmaniac '93 | ecw_house_party_sk_1_2_0005 | 92 | 34 | 0 | 0 | 8 | 8/1/0/0 | 0 | 2/4/0 |
| Little Guido | ecw_house_party_sk_1_2_0101 | 106 | 33 | 0 | 1 | 8 | 6/3/0/0 | 0 | 8/2/0 |
| Steve Corino | ecw_house_party_sk_1_2_0102 | 92 | 36 | 0 | 1 | 8 | 6/3/0/0 | 0 | 5/2/0 |
| Raven | ecw_house_party_sk_1_2_0103 | 90 | 40 | 0 | 1 | 8 | 3/6/0/0 | 3 | 3/1/0 |
| Stevie Richards | ecw_house_party_sk_1_2_0104 | 100 | 36 | 0 | 1 | 8 | 7/2/0/0 | 0 | 3/1/0 |
| Pitbull 1 | ecw_house_party_sk_1_2_0105 | 96 | 36 | 0 | 0 | 8 | 6/3/0/0 | 0 | 5/2/0 |
| Pitbull 2 | ecw_house_party_sk_1_2_0106 | 96 | 36 | 0 | 0 | 8 | 6/3/0/0 | 0 | 5/2/0 |
| 2 Cold Scorpio | ecw_house_party_sk_1_2_0107 | 100 | 37 | 2 | 1 | 8 | 7/2/0/0 | 0 | 6/2/1 |
| Psicosis | ecw_house_party_sk_1_2_0108 | 94 | 41 | 4 | 1 | 7 | 7/2/0/0 | 0 | 7/2/1 |
| Masato Tanaka | ecw_house_party_sk_1_2_0109 | 100 | 33 | 0 | 0 | 7 | 6/3/0/0 | 0 | 12/1/0 |
| Tracy Smothers | ecw_house_party_sk_1_2_010b | 106 | 26 | 0 | 0 | 8 | 8/1/0/0 | 0 | 4/0/0 |
| Jerry Lynn | ecw_house_party_sk_1_2_0201 | 89 | 47 | 2 | 0 | 7 | 4/5/0/0 | 2 | 11/4/0 |
| Tommy Dreamer | ecw_house_party_sk_1_2_0202 | 101 | 34 | 0 | 0 | 8 | 7/2/0/0 | 0 | 4/2/0 |
| Mike Awesome | ecw_house_party_sk_1_2_0203 | 95 | 39 | 2 | 1 | 8 | 6/3/0/0 | 0 | 11/1/1 |
| Yoshihiro Tajiri | ecw_house_party_sk_1_2_0204 | 99 | 39 | 0 | 1 | 8 | 6/3/0/0 | 0 | 4/4/0 |
| Lance Storm | ecw_house_party_sk_1_2_0301 | 95 | 41 | 0 | 1 | 8 | 4/5/0/0 | 2 | 6/2/0 |
| Justin Credible | ecw_house_party_sk_1_2_0302 | 107 | 29 | 0 | 1 | 8 | 8/1/0/0 | 0 | 7/0/0 |
| Chris Candido | ecw_house_party_sk_1_2_0303 | 102 | 33 | 0 | 0 | 7 | 7/2/0/0 | 0 | 11/2/0 |
| Sabu | ecw_house_party_sk_1_2_0304 | 105 | 32 | 0 | 1 | 8 | 7/2/0/0 | 0 | 8/0/0 |
| Balls Mahoney | ecw_house_party_sk_1_2_0401 | 93 | 35 | 0 | 0 | 8 | 7/2/0/0 | 0 | 3/1/0 |
| Axl Rotten | ecw_house_party_sk_1_2_0402 | 95 | 35 | 0 | 0 | 8 | 5/4/0/0 | 3 | 5/2/0 |
| Mikey Whipwreck | ecw_house_party_sk_1_2_0403 | 100 | 38 | 0 | 0 | 7 | 6/3/0/0 | 0 | 10/4/0 |
| New Jack | ecw_house_party_sk_1_2_0404 | 98 | 33 | 0 | 0 | 7 | 8/1/0/0 | 0 | 11/2/0 |
| Mustafa | ecw_house_party_sk_1_2_0405 | 95 | 35 | 0 | 0 | 7 | 8/1/0/0 | 0 | 7/4/0 |
| Rob Van Dam | ecw_house_party_sk_1_2_0406 | 93 | 46 | 0 | 0 | 8 | 2/7/0/0 | 4 | 8/7/0 |
| Tony Mamaluke | ecw_house_party_sk_1_2_0502 | 98 | 34 | 0 | 1 | 8 | 6/3/0/0 | 0 | 6/2/0 |
| Cactus Jack | ecw_house_party_sk_1_2_0503 | 101 | 28 | 0 | 0 | 8 | 6/3/0/0 | 0 | 7/0/0 |
| Super Crazy | ecw_house_party_sk_1_2_0504 | 107 | 32 | 0 | 1 | 7 | 7/2/0/0 | 0 | 19/4/0 |
| Rhino | ecw_house_party_sk_1_2_0505 | 87 | 40 | 0 | 1 | 8 | 8/1/0/0 | 0 | 9/0/0 |
| The Blue Meanie | ecw_house_party_sk_1_2_0506 | 98 | 31 | 0 | 0 | 8 | 7/2/0/0 | 0 | 1/1/0 |
| Super Nova | ecw_house_party_sk_1_2_0507 | 102 | 38 | 0 | 0 | 8 | 8/1/0/0 | 0 | 7/2/0 |
| D-Von Dudley | ecw_house_party_sk_1_2_0601 | 97 | 36 | 0 | 0 | 8 | 7/2/0/0 | 0 | 6/1/0 |
| Bubba Ray Dudley | ecw_house_party_sk_1_2_0602 | 99 | 35 | 0 | 0 | 7 | 7/2/0/0 | 0 | 13/2/0 |
| Spike Dudley | ecw_house_party_sk_1_2_0603 | 100 | 37 | 0 | 1 | 8 | 6/3/0/0 | 0 | 2/1/0 |
| Taz | ecw_house_party_sk_1_2_0701 | 92 | 36 | 0 | 0 | 8 | 6/3/0/0 | 0 | 2/4/0 |
| Rey Misterio Jr. | ecw_house_party_sk_1_2_0702 | 103 | 37 | 2 | 0 | 7 | 7/2/0/0 | 0 | 4/1/1 |
| Juventud Guerrera | ecw_house_party_sk_1_2_0704 | 105 | 35 | 0 | 0 | 8 | 7/2/0/0 | 0 | 3/0/0 |
| "Flyboy" Rocco Rock | ecw_house_party_sk_1_2_0801 | 98 | 35 | 0 | 0 | 8 | 6/3/0/0 | 1 | 1/2/0 |
| Johnny Grunge | ecw_house_party_sk_1_2_0802 | 89 | 41 | 0 | 0 | 8 | 3/6/0/0 | 4 | 4/2/0 |
| Perry Saturn | ecw_house_party_sk_1_2_0803 | 97 | 39 | 0 | 1 | 8 | 6/3/0/0 | 0 | 9/4/0 |
| John Kronus | ecw_house_party_sk_1_2_0804 | 96 | 38 | 2 | 1 | 8 | 6/3/0/0 | 0 | 12/2/0 |
| Tony Devito | ecw_house_party_sk_1_2_0901 | 97 | 36 | 0 | 0 | 8 | 6/3/0/0 | 0 | 0/1/0 |
| Spanish Angel | ecw_house_party_sk_1_2_0902 | 101 | 31 | 0 | 0 | 8 | 6/3/0/0 | 0 | 3/1/0 |
| J.T. Smith | ecw_house_party_sk_1_2_0903 | 99 | 34 | 0 | 1 | 8 | 7/2/0/0 | 0 | 6/2/0 |
| Dudley Dudley | ecw_house_party_sk_1_2_0904 | 102 | 32 | 0 | 0 | 8 | 6/3/0/0 | 0 | 3/1/0 |
| Big Dick Dudley | ecw_house_party_sk_1_2_0905 | 94 | 33 | 0 | 0 | 8 | 7/2/0/0 | 0 | 1/0/0 |
| HOS | ecw_house_party_sk_1_2_0a01 | 86 | 33 | 0 | 1 | 8 | 7/2/0/0 | 0 | 0/0/0 |
| Dawn Marie | ecw_house_party_sk_1_2_0a02 | 98 | 38 | 0 | 1 | 8 | 6/3/0/0 | 0 | 6/2/0 |
| Francine | ecw_house_party_sk_1_2_0a03 | 97 | 33 | 2 | 0 | 8 | 7/2/0/0 | 0 | 2/1/0 |
| Paul E. Dangerously | ecw_house_party_sk_1_2_0a04 | 104 | 33 | 0 | 1 | 8 | 6/3/0/0 | 1 | 8/0/0 |
| Bill Alfonso | ecw_house_party_sk_1_2_0a05 | 104 | 33 | 0 | 1 | 8 | 6/3/0/0 | 1 | 8/0/0 |
| Beulah McGillicutty | ecw_house_party_sk_1_2_0a06 | 102 | 32 | 0 | 0 | 8 | 7/2/0/0 | 0 | 5/2/0 |
| Jazz | ecw_house_party_sk_1_2_0a07 | 104 | 31 | 0 | 0 | 8 | 7/2/0/0 | 0 | 5/1/0 |
| Mikey Whipwreck '00 | ecw_house_party_sk_1_2_0a08 | 104 | 36 | 0 | 0 | 7 | 7/2/0/0 | 0 | 11/3/0 |
| Chris Hamrick | ecw_house_party_sk_1_2_0c01 | 93 | 42 | 0 | 1 | 8 | 6/3/0/0 | 0 | 8/2/0 |
| Julio Dinero | ecw_house_party_sk_1_2_0c02 | 98 | 39 | 0 | 0 | 8 | 5/4/0/0 | 1 | 9/1/0 |
| Eddy Guerrero | ecw_house_party_sk_1_2_0c03 | 93 | 45 | 0 | 0 | 8 | 7/2/0/0 | 0 | 6/2/0 |
| Dean Malenko | ecw_house_party_sk_1_2_0c04 | 91 | 41 | 2 | 1 | 8 | 7/2/0/0 | 0 | 3/3/0 |
| Al Snow | ecw_house_party_sk_1_2_0c05 | 98 | 34 | 0 | 1 | 8 | 7/2/0/0 | 0 | 2/0/0 |
| Brian Lee | ecw_house_party_sk_1_2_0c06 | 97 | 34 | 0 | 0 | 8 | 6/3/0/0 | 0 | 3/0/0 |

### Hulkamania 64 Beta 2 (79 records)

| Wrestler | Stable ID | A | B | C | D | E | Taunts A/B/C/E | "Angle 01" | Specials A/B/other |
|---|---|---:|---:|---:|---:|---:|---|---:|---|
| THE ULTIMATE WARRIOR | hulkamania64_beta2_0001 | 74 | 45 | 6 | 1 | 15 | 2/0/6/1 | 0 | 2/3/3 |
| ROAD WARRIOR HAWK | hulkamania64_beta2_0105 | 79 | 49 | 2 | 1 | 11 | 5/0/2/2 | 0 | 2/2/0 |
| ROWDY RODDY PIPER | hulkamania64_beta2_0107 | 70 | 52 | 6 | 0 | 9 | 3/0/6/0 | 0 | 6/4/0 |
| BRIAN KNOBBS | hulkamania64_beta2_0108 | 79 | 51 | 3 | 0 | 8 | 6/0/3/0 | 0 | 1/1/0 |
| JERRY SAGGS | hulkamania64_beta2_0109 | 83 | 48 | 3 | 0 | 8 | 6/0/3/0 | 0 | 1/1/0 |
| JIMMY HART | hulkamania64_beta2_010b | 74 | 49 | 1 | 0 | 8 | 8/0/1/0 | 0 | 1/0/0 |
| HACKSAW JIM DUGGAN | hulkamania64_beta2_0201 | 72 | 49 | 4 | 0 | 10 | 4/0/4/1 | 0 | 14/2/0 |
| BRUTUS BEEFCAKE | hulkamania64_beta2_0202 | 75 | 52 | 1 | 1 | 11 | 6/0/1/2 | 0 | 6/3/0 |
| JAKE THE SNAKE ROBERTS | hulkamania64_beta2_0203 | 74 | 48 | 4 | 0 | 10 | 5/0/4/0 | 0 | 4/2/0 |
| RICKY THE DRAGON STEAMBOAT | hulkamania64_beta2_0204 | 83 | 48 | 4 | 1 | 11 | 5/0/4/0 | 0 | 11/2/0 |
| HULK HOGAN | hulkamania64_beta2_0002 | 64 | 54 | 7 | 1 | 10 | 1/0/7/1 | 0 | 6/4/1 |
| BIG BOSSMAN | hulkamania64_beta2_0301 | 79 | 49 | 3 | 0 | 9 | 6/0/3/0 | 0 | 2/6/0 |
| AKEEM | hulkamania64_beta2_0302 | 77 | 52 | 3 | 0 | 8 | 6/0/3/0 | 0 | 3/5/0 |
| TYPHOON | hulkamania64_beta2_0303 | 79 | 44 | 1 | 0 | 8 | 8/0/1/0 | 0 | 3/5/0 |
| MACHO MAN RANDY SAVAGE | hulkamania64_beta2_0304 | 78 | 47 | 5 | 1 | 10 | 4/0/5/0 | 0 | 6/5/0 |
| RAVISHING RICK RUDE | hulkamania64_beta2_0401 | 86 | 42 | 3 | 0 | 11 | 5/0/3/1 | 0 | 2/2/0 |
| HONKY TONK MAN | hulkamania64_beta2_0402 | 73 | 54 | 3 | 0 | 9 | 6/0/3/0 | 0 | 9/1/0 |
| MR. PERFECT | hulkamania64_beta2_0403 | 73 | 51 | 5 | 1 | 11 | 4/0/5/0 | 0 | 6/2/0 |
| TULLY BLANCHARD | hulkamania64_beta2_0404 | 78 | 49 | 3 | 0 | 8 | 6/0/3/0 | 0 | 10/2/0 |
| ARN ANDERSON | hulkamania64_beta2_0405 | 78 | 51 | 3 | 0 | 8 | 6/0/3/0 | 0 | 7/5/1 |
| KOKO B. WARE | hulkamania64_beta2_0406 | 79 | 53 | 4 | 1 | 12 | 2/0/4/3 | 0 | 2/5/1 |
| SGT. SLAUGHTER | hulkamania64_beta2_0003 | 68 | 51 | 6 | 0 | 11 | 1/0/6/2 | 0 | 1/3/0 |
| THE IRON SHEIK | hulkamania64_beta2_0502 | 78 | 45 | 2 | 0 | 12 | 5/0/2/2 | 0 | 3/4/1 |
| BUSHWHACKER LUKE | hulkamania64_beta2_0503 | 71 | 55 | 4 | 1 | 8 | 5/0/4/0 | 0 | 0/0/0 |
| BUSHWHACKER BUTCH | hulkamania64_beta2_0504 | 71 | 56 | 4 | 0 | 8 | 5/0/4/0 | 0 | 0/0/0 |
| VIRGIL | hulkamania64_beta2_0505 | 82 | 50 | 4 | 0 | 9 | 5/0/4/0 | 0 | 3/5/1 |
| JIM NEIDHART | hulkamania64_beta2_0506 | 74 | 53 | 3 | 0 | 10 | 5/0/3/1 | 0 | 1/1/0 |
| BRET HART | hulkamania64_beta2_0507 | 77 | 54 | 3 | 0 | 9 | 6/0/3/0 | 0 | 2/3/0 |
| CRUSH | hulkamania64_beta2_0601 | 80 | 50 | 2 | 0 | 9 | 7/0/2/0 | 0 | 5/4/0 |
| AX | hulkamania64_beta2_0602 | 80 | 46 | 1 | 0 | 8 | 8/0/1/0 | 0 | 5/5/0 |
| SMASH | hulkamania64_beta2_0603 | 78 | 47 | 2 | 0 | 8 | 7/0/2/0 | 0 | 5/3/0 |
| HAKU | hulkamania64_beta2_0701 | 74 | 55 | 2 | 1 | 9 | 7/0/2/0 | 0 | 11/5/0 |
| SID JUSTICE | hulkamania64_beta2_0004 | 82 | 47 | 3 | 0 | 9 | 5/0/3/1 | 0 | 2/1/0 |
| DAVEY BOY SMITH | hulkamania64_beta2_0702 | 87 | 47 | 2 | 0 | 8 | 7/0/2/0 | 0 | 3/4/0 |
| ANDRE THE GIANT | hulkamania64_beta2_0704 | 68 | 48 | 4 | 1 | 9 | 5/0/4/0 | 0 | 2/0/0 |
| PAUL ROMA | hulkamania64_beta2_0801 | 78 | 59 | 3 | 1 | 9 | 6/0/3/0 | 0 | 2/3/0 |
| HERCULES | hulkamania64_beta2_0802 | 84 | 44 | 2 | 0 | 9 | 7/0/2/0 | 0 | 7/5/0 |
| SHAWN MICHAELS | hulkamania64_beta2_0803 | 88 | 51 | 2 | 1 | 8 | 7/0/2/0 | 0 | 6/3/0 |
| MARTY JANETTY | hulkamania64_beta2_0804 | 91 | 48 | 2 | 0 | 9 | 7/0/2/0 | 0 | 4/1/0 |
| BARBARIAN | hulkamania64_beta2_0901 | 86 | 47 | 2 | 1 | 8 | 7/0/2/0 | 0 | 3/2/0 |
| WARLORD | hulkamania64_beta2_0902 | 83 | 44 | 2 | 0 | 9 | 7/0/2/0 | 0 | 7/4/0 |
| RAZOR RAMON | hulkamania64_beta2_0903 | 84 | 43 | 5 | 0 | 9 | 4/0/5/0 | 0 | 9/0/0 |
| RICK STEINER | hulkamania64_beta2_0904 | 85 | 43 | 2 | 0 | 8 | 7/0/2/0 | 0 | 2/5/0 |
| RIC FLAIR | hulkamania64_beta2_0005 | 78 | 42 | 7 | 1 | 9 | 2/0/7/0 | 0 | 4/4/1 |
| SCOTT STEINER | hulkamania64_beta2_0905 | 84 | 46 | 2 | 0 | 8 | 7/0/2/0 | 0 | 4/3/0 |
| UNDERTAKER | hulkamania64_beta2_0101 | 78 | 45 | 4 | 0 | 9 | 5/0/4/0 | 0 | 4/5/0 |
| ZEUS | hulkamania64_beta2_0a01 | 83 | 44 | 2 | 0 | 9 | 7/0/2/0 | 0 | 7/4/0 |
| KAMALA | hulkamania64_beta2_0a02 | 79 | 45 | 1 | 1 | 9 | 7/0/1/1 | 0 | 5/4/1 |
| PAPA SHANGO | hulkamania64_beta2_0a03 | 77 | 47 | 3 | 1 | 10 | 5/0/3/1 | 0 | 2/1/0 |
| EARTHQUAKE | hulkamania64_beta2_0102 | 75 | 44 | 1 | 0 | 12 | 6/0/1/2 | 0 | 4/5/0 |
| MR. FUJI | hulkamania64_beta2_0a04 | 81 | 47 | 1 | 1 | 9 | 8/0/1/0 | 0 | 1/0/0 |
| THE MOUNTIE | hulkamania64_beta2_0a05 | 78 | 53 | 2 | 0 | 7 | 7/0/2/0 | 0 | 2/4/0 |
| BOBBY HEENAN | hulkamania64_beta2_0a06 | 74 | 49 | 1 | 0 | 8 | 8/0/1/0 | 0 | 1/0/0 |
| GREG VALENTINE | hulkamania64_beta2_0a07 | 76 | 51 | 4 | 0 | 8 | 5/0/4/0 | 0 | 1/4/0 |
| OWEN HART | hulkamania64_beta2_0d01 | 82 | 52 | 3 | 1 | 8 | 6/0/3/0 | 0 | 4/4/0 |
| TEXAS TORNADO | hulkamania64_beta2_0d02 | 76 | 50 | 3 | 0 | 10 | 4/0/3/2 | 0 | 4/7/1 |
| TITO SANTANA | hulkamania64_beta2_0d03 | 86 | 50 | 3 | 1 | 9 | 6/0/3/0 | 0 | 2/1/0 |
| RICK MARTEL | hulkamania64_beta2_0d04 | 84 | 53 | 2 | 1 | 8 | 7/0/2/0 | 0 | 5/1/0 |
| TED DIBIASE | hulkamania64_beta2_0103 | 72 | 50 | 5 | 1 | 11 | 3/0/5/1 | 0 | 7/4/0 |
| BAD NEWS BROWN | hulkamania64_beta2_0d05 | 74 | 52 | 2 | 0 | 9 | 7/0/2/0 | 0 | 0/0/0 |
| DUSTY RHODES | hulkamania64_beta2_0d06 | 70 | 50 | 5 | 0 | 9 | 4/0/5/0 | 0 | 7/3/0 |
| DINO BRAVO | hulkamania64_beta2_0d07 | 84 | 46 | 1 | 0 | 8 | 8/0/1/0 | 0 | 2/0/0 |
| BAM BAM BIGELOW | hulkamania64_beta2_0d08 | 81 | 48 | 5 | 0 | 9 | 4/0/5/0 | 0 | 5/3/0 |
| PAUL ORNDORFF | hulkamania64_beta2_0d09 | 78 | 48 | 4 | 1 | 9 | 5/0/4/0 | 0 | 1/3/1 |
| JIMMY SNUKA | hulkamania64_beta2_0d0a | 70 | 55 | 6 | 0 | 13 | 0/0/6/3 | 0 | 1/1/0 |
| NIKOLAI VOLKOV | hulkamania64_beta2_0d0b | 74 | 51 | 2 | 0 | 11 | 6/0/2/1 | 0 | 0/0/0 |
| JIM BRUNZELL | hulkamania64_beta2_0d0c | 80 | 51 | 3 | 1 | 5 | 6/0/3/0 | 0 | 0/0/0 |
| MR.USA TONY ATLAS | hulkamania64_beta2_0d0e | 81 | 48 | 2 | 0 | 8 | 7/0/2/0 | 0 | 1/0/0 |
| IRWIN R. SCHYSTER | hulkamania64_beta2_0104 | 82 | 47 | 3 | 1 | 7 | 6/0/3/0 | 0 | 6/1/0 |
| ROCKY JOHNSON | hulkamania64_beta2_0d0f | 82 | 53 | 1 | 1 | 4 | 8/0/1/0 | 0 | 0/0/0 |
| HILLBILLY JIM | hulkamania64_beta2_0d10 | 76 | 44 | 1 | 0 | 11 | 4/0/1/4 | 0 | 1/0/0 |
| AFA | hulkamania64_beta2_0d11 | 84 | 51 | 1 | 0 | 7 | 8/0/1/0 | 0 | 1/0/0 |
| SIKA | hulkamania64_beta2_0d12 | 85 | 50 | 1 | 0 | 7 | 8/0/1/0 | 0 | 1/0/0 |
| ADRIAN ADONIS | hulkamania64_beta2_0d13 | 77 | 51 | 2 | 0 | 4 | 7/0/2/0 | 0 | 0/0/0 |
| JUNK YARD DOG | hulkamania64_beta2_0d14 | 79 | 48 | 3 | 0 | 10 | 6/0/3/0 | 0 | 4/2/0 |
| DON MURACO | hulkamania64_beta2_0d15 | 75 | 51 | 3 | 0 | 4 | 6/0/3/0 | 0 | 0/1/0 |
| COWBOY BOB ORTON | hulkamania64_beta2_0d16 | 77 | 46 | 4 | 0 | 4 | 5/0/4/0 | 0 | 0/0/0 |
| RON BASS | hulkamania64_beta2_0d17 | 77 | 48 | 4 | 0 | 8 | 5/0/4/0 | 0 | 1/0/0 |
| HARLEY RACE | hulkamania64_beta2_0d18 | 80 | 50 | 2 | 1 | 8 | 7/0/2/0 | 0 | 8/6/0 |

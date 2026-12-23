# Hulkamania 64 Beta 2 — taunt mapping audit

Date: 2026-12-22. Every supported wrestler (79), every taunt slot (227–235: the nine in-match taunt slots of the No Mercy moveset). Data: the conversion reports of the old build (= prerelease 0e96970) and the new build.

## Cause

- The old build gave each source taunt its **own animation** (copied from Hulkamania into the wrestler's `moves/` folder) laid on a stock "carrier" move: the first ranked No Mercy move of the same kind — for most taunts **14160 "Angle 01"** (Kurt Angle's kneeling taunt) or 15790/15580 "Austin".
- When the own animations play, the carrier is not seen. The user saw the Angle taunt on many wrestlers, so the own animations did not play in that installation and the carrier was shown. A likely reason is the mod's move-library check (`mod/src/movex.c` `lib_ok()`: the exe's library count/stamp must match, else every library and own move is switched off); this depends on the user's installation and is **Unknown** until the game log ("[moves]" lines) is seen.
- Many source taunts have a frame-identical No Mercy animation (e.g. "taunt 60 - Dogface Gremlin" = No Mercy 10720 "Taunt 167"), so the own-animation path was never needed for them.

## Fix

`ri_wmmoves.cpp` (Hulkamania only, slots 227–235): **native first**.

1. **Exact:** a No Mercy animation whose keyframes equal the source's (the converter's `native_exact` test).
2. **Closest:** otherwise the No Mercy taunt of the same kind with the most similar motion (`taunt_motion_similarity`: joint angles at nine sampled keys, end pose must match, length within 2×), each source taunt kept on a distinct target where one exists; the top three alternatives are written to the report.
3. **Manual (character-specific):** reserved for slots where 1 and 2 find nothing. **Not needed:** every filled slot found an exact or close match (lowest similarity 58 %, median 100 %).
4. The old own-animation path stays as the last fallback (used 0 times).

No animation ID is invented: every target is a stock No Mercy move read from the local No Mercy ROM and validated by the converter (packing, kind, flags). Other move categories, finishers, movesets and AI fields are unchanged (moves.json differs only in slots 227–235; wrestler.json only in its packed `moveset` of the same taunts).

## Statistics

| Measure | Before | After |
| --- | --- | --- |
| Filled taunt slots | 679 | 679 |
| Own source animation on a stock carrier | 552 | 0 |
| Identical stock animation | 127 | 444 (exact) |
| Closest stock animation | 0 | 235 |
| Manual character-specific | 0 | 0 |
| Slots showing "Angle 01" if own animations do not play | 272 | 0 |
| Slots showing "Austin" | 135 | 0 |
| Distinct destination animations, whole roster | 43 | 122 |
| Distinct taunts per wrestler (average of 9 slots) | 5.08 | 7.80 |
| Wrestlers with corrected taunts | — | 79 |

Most used after the fix: Taunt 001 (65), Taunt 009 (49), Taunt 005 (34), Taunt 008 (32), Taunt 013 (26). These follow the **source**: e.g. 52 wrestlers carry Hulkamania's own "taunt 10", mapped to Taunt 001 (similarity 100 %). That repetition exists in the hack itself.

## Every slot

| Wrestler | Slot | Source taunt | Before (shown) | After | Type | Similarity | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| THE ULTIMATE WARRIOR | 227 | taunt 88 - finger slap (8720) | Angle 01 (own anim on carrier) | Godfather 02 (14380) | closest | 68 | Asset-verified |
| THE ULTIMATE WARRIOR | 228 | taunt 89 - Rutten vault (8730) | Angle 01 (own anim on carrier) | Taunt 053 (15390) | closest | 61 | Asset-verified |
| THE ULTIMATE WARRIOR | 229 | taunt 90 - arm pose - bow (8740) | Angle 01 (own anim on carrier) | Kane 02 (14440) | closest | 65 | Asset-verified |
| THE ULTIMATE WARRIOR | 230 | taunt 08 - Warrior press (12270) | Angle 01 (own anim on carrier) | Undertaker 02 (14760) | closest | 68 | Asset-verified |
| THE ULTIMATE WARRIOR | 231 | X-Pac - repeated arms back (12550) | X-Pac (identical) | X-Pac (15700) | exact |  | Asset-verified |
| THE ULTIMATE WARRIOR | 232 | taunt 11 - both arms up wolfpac (9320) | Austin (own anim on carrier) | Taunt 001 (15890) | closest | 66 | Asset-verified |
| THE ULTIMATE WARRIOR | 233 | taunt 02 - point to crowd (9370) | Taunt 004 (own anim on carrier) | Taunt 004 (11340) | closest | 100 | Asset-verified |
| THE ULTIMATE WARRIOR | 234 | taunt 07 (12850) | HBK (own anim on carrier) | Taunt 010 (15990) | exact |  | Asset-verified |
| HULK HOGAN | 227 | Mr. Ass 02 - smack it? (11990) | Angle 01 (own anim on carrier) | Sexay 02 (14630) | closest | 68 | Asset-verified |
| HULK HOGAN | 229 | Road Dogg - robot dance (12000) | Angle 01 (own anim on carrier) | Taunt 174 (10790) | closest | 69 | Asset-verified |
| HULK HOGAN | 230 | Mr. Ass 01 - censored (11980) | Angle 01 (own anim on carrier) | Taunt 030 (15160) | closest | 61 | Asset-verified |
| HULK HOGAN | 231 | taunt 20 - rosing throat slash (9270) | Austin (own anim on carrier) | Buh Buh (15600) | closest | 68 | Asset-verified |
| HULK HOGAN | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| HULK HOGAN | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| HULK HOGAN | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| HULK HOGAN | 235 | Road Dogg - robot dance (12000) | Angle 01 (own anim on carrier) | Taunt 174 (10790) | closest | 69 | Asset-verified |
| SGT. SLAUGHTER | 227 | taunt 112 - take a rest (8960) | Angle 01 (own anim on carrier) | Taunt 139 (10440) | closest | 66 | Asset-verified |
| SGT. SLAUGHTER | 228 | taunt 111 - power fist up (8950) | Angle 01 (own anim on carrier) | Sexay 02 (14630) | closest | 66 | Asset-verified |
| SGT. SLAUGHTER | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| SGT. SLAUGHTER | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| SGT. SLAUGHTER | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| SGT. SLAUGHTER | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| SGT. SLAUGHTER | 235 | taunt 111 - power fist up (8950) | Angle 01 (own anim on carrier) | Sexay 02 (14630) | closest | 66 | Asset-verified |
| SID JUSTICE | 228 | @OS@Oi@Od (11850) | Taunt 031 (own anim on carrier) | Taunt 031 (15170) | exact |  | Asset-verified |
| SID JUSTICE | 229 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| SID JUSTICE | 230 | taunt 30 - It's over!!! (12490) | Taunt 015 (own anim on carrier) | Taunt 015 (15010) | exact |  | Asset-verified |
| SID JUSTICE | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| SID JUSTICE | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| SID JUSTICE | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| SID JUSTICE | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| SID JUSTICE | 235 | @OS@Oi@Od (11850) | Taunt 031 (own anim on carrier) | Taunt 031 (15170) | exact |  | Asset-verified |
| RIC FLAIR | 227 | taunt 45 - mimic slap and knee shake (8290) | Angle 01 (own anim on carrier) | Taunt 148 (10530) | closest | 66 | Asset-verified |
| RIC FLAIR | 228 | taunt 41 - chest out (8250) | Angle 01 (own anim on carrier) | Taunt 103 (10080) | closest | 68 | Asset-verified |
| RIC FLAIR | 229 | taunt 47 (8310) | Angle 01 (own anim on carrier) | Taunt 014 (15000) | closest | 67 | Asset-verified |
| RIC FLAIR | 230 | taunt 46 - tap leg (8300) | Angle 01 (own anim on carrier) | Taunt 010 (14960) | closest | 67 | Asset-verified |
| RIC FLAIR | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| RIC FLAIR | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| RIC FLAIR | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| RIC FLAIR | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RIC FLAIR | 235 | taunt 46 - tap leg (8300) | Angle 01 (own anim on carrier) | Taunt 010 (14960) | closest | 67 | Asset-verified |
| UNDERTAKER | 227 | Kane 01 - adjust glove (11930) | Kane 01 (own anim on carrier) | Kane 01 (14430) | exact |  | Asset-verified |
| UNDERTAKER | 228 | Undertaker 01 - spooky look up (12110) | Undertaker 01 (own anim on carrier) | Undertaker 01 (14750) | exact |  | Asset-verified |
| UNDERTAKER | 229 | Undertaker 02 - slow throat slash (12120) | Undertaker 02 (own anim on carrier) | Undertaker 02 (14760) | exact |  | Asset-verified |
| UNDERTAKER | 230 | Undertaker (11680) | Angle 01 (own anim on carrier) | Benoit (14220) | closest | 68 | Asset-verified |
| UNDERTAKER | 231 | Undertaker - power of the urn (12540) | Undertaker (own anim on carrier) | Undertaker (15690) | closest | 100 | Asset-verified |
| UNDERTAKER | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| UNDERTAKER | 233 | taunt 04 - slash throat (9390) | Taunt 006 (identical) | Taunt 006 (11360) | exact |  | Asset-verified |
| UNDERTAKER | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| UNDERTAKER | 235 | Undertaker (11680) | Angle 01 (own anim on carrier) | Benoit (14220) | closest | 68 | Asset-verified |
| EARTHQUAKE | 227 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| EARTHQUAKE | 228 | The Rock - get up! (12100) | Angle 01 (own anim on carrier) | Taunt 179 (10840) | exact |  | Asset-verified |
| EARTHQUAKE | 229 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| EARTHQUAKE | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| EARTHQUAKE | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| EARTHQUAKE | 233 | taunt 04 - slash throat (9390) | Taunt 006 (identical) | Taunt 006 (11360) | exact |  | Asset-verified |
| EARTHQUAKE | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| TED DIBIASE | 228 | taunt 131 - walk in circle and spin arm - piledriver (9150) | Angle 01 (own anim on carrier) | Taunt 057 (15430) | closest | 64 | Asset-verified |
| TED DIBIASE | 229 | taunt 132 - tense pose (9160) | Angle 01 (own anim on carrier) | Taunt 012 (14980) | closest | 68 | Asset-verified |
| TED DIBIASE | 230 | taunt 133 - World tour rage (9170) | Angle 01 (own anim on carrier) | Taunt 013 (14990) | closest | 68 | Asset-verified |
| TED DIBIASE | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| TED DIBIASE | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| TED DIBIASE | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| TED DIBIASE | 234 | taunt 09 (12870) | HBK (own anim on carrier) | Taunt 012 (16010) | closest | 100 | Asset-verified |
| TED DIBIASE | 235 | taunt 133 - World tour rage (9170) | Angle 01 (own anim on carrier) | Taunt 013 (14990) | closest | 68 | Asset-verified |
| IRWIN R. SCHYSTER | 227 | taunt 122 - come on - 1 hand (9060) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | exact |  | Asset-verified |
| IRWIN R. SCHYSTER | 228 | taunt 03 - it's over (12220) | Angle 01 (own anim on carrier) | Taunt 117 (10220) | exact |  | Asset-verified |
| IRWIN R. SCHYSTER | 229 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| IRWIN R. SCHYSTER | 230 | taunt 71 - rotate arm once (8550) | Angle 01 (own anim on carrier) | Taunt 073 (9780) | exact |  | Asset-verified |
| IRWIN R. SCHYSTER | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| IRWIN R. SCHYSTER | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| IRWIN R. SCHYSTER | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| IRWIN R. SCHYSTER | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| IRWIN R. SCHYSTER | 235 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 227 | taunt 75 - slash throat - look out (8590) | Angle 01 (own anim on carrier) | Taunt 102 (10070) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 228 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 229 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 231 | taunt 12 - elbow back (9190) | Austin (own anim on carrier) | Taunt 014 (11140) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 232 | taunt 04 - Booker raise the roof (12730) | Austin (own anim on carrier) | Taunt 001 (15890) | closest | 72 | Asset-verified |
| ROAD WARRIOR HAWK | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| ROAD WARRIOR HAWK | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| ROWDY RODDY PIPER | 227 | taunt 103 - Mascaras bow (8870) | Angle 01 (own anim on carrier) | Taunt 148 (10530) | closest | 67 | Asset-verified |
| ROWDY RODDY PIPER | 228 | taunt 104 - rotate arm angled (8880) | Angle 01 (own anim on carrier) | Taunt 029 (15150) | closest | 70 | Asset-verified |
| ROWDY RODDY PIPER | 229 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| ROWDY RODDY PIPER | 230 | taunt 120 - shuffle and shadowbox (9040) | Angle 01 (own anim on carrier) | Taunt 077 (9820) | closest | 68 | Asset-verified |
| ROWDY RODDY PIPER | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| ROWDY RODDY PIPER | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| ROWDY RODDY PIPER | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| ROWDY RODDY PIPER | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| ROWDY RODDY PIPER | 235 | taunt 120 - shuffle and shadowbox (9040) | Angle 01 (own anim on carrier) | Taunt 077 (9820) | closest | 68 | Asset-verified |
| BRIAN KNOBBS | 227 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| BRIAN KNOBBS | 228 | taunt 109 - up yours (8930) | Angle 01 (own anim on carrier) | Taunt 182 (10870) | exact |  | Asset-verified |
| BRIAN KNOBBS | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| BRIAN KNOBBS | 230 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| BRIAN KNOBBS | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BRIAN KNOBBS | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| BRIAN KNOBBS | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| BRIAN KNOBBS | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| BRIAN KNOBBS | 235 | taunt 126 - slash throat quick (9100) | Angle 01 (own anim on carrier) | Taunt 096 (10010) | exact |  | Asset-verified |
| JERRY SAGGS | 227 | taunt 109 - up yours (8930) | Angle 01 (own anim on carrier) | Taunt 182 (10870) | exact |  | Asset-verified |
| JERRY SAGGS | 228 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| JERRY SAGGS | 229 | taunt 53 - shake head - adjust tights (8370) | Angle 01 (own anim on carrier) | Taunt 202 (11070) | exact |  | Asset-verified |
| JERRY SAGGS | 230 | taunt 122 - come on - 1 hand (9060) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | exact |  | Asset-verified |
| JERRY SAGGS | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| JERRY SAGGS | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| JERRY SAGGS | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| JERRY SAGGS | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| JERRY SAGGS | 235 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| JIMMY HART | 227 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| JIMMY HART | 228 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| JIMMY HART | 229 | taunt 32 - Oh, you (12510) | Angle 01 (own anim on carrier) | Taunt 063 (15490) | exact |  | Asset-verified |
| JIMMY HART | 230 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| JIMMY HART | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| JIMMY HART | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| JIMMY HART | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| JIMMY HART | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| JIMMY HART | 235 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| HACKSAW JIM DUGGAN | 227 | taunt 96 - Sting howl (8800) | Angle 01 (own anim on carrier) | Saturn (14580) | closest | 68 | Asset-verified |
| HACKSAW JIM DUGGAN | 228 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| HACKSAW JIM DUGGAN | 229 | taunt 58 - arms out - beckon (8420) | Angle 01 (own anim on carrier) | Taunt 136 (10410) | exact |  | Asset-verified |
| HACKSAW JIM DUGGAN | 231 | taunt 14 - excited victory (9210) | Austin (own anim on carrier) | Taunt 016 (11160) | exact |  | Asset-verified |
| HACKSAW JIM DUGGAN | 232 | taunt 13 - pump fist 5 times (9340) | Austin (own anim on carrier) | Taunt 010 (11260) | exact |  | Asset-verified |
| HACKSAW JIM DUGGAN | 233 | taunt 02 - point to crowd (9370) | Taunt 004 (own anim on carrier) | Taunt 004 (11340) | closest | 100 | Asset-verified |
| HACKSAW JIM DUGGAN | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| HACKSAW JIM DUGGAN | 235 | taunt 96 - Sting howl (8800) | Angle 01 (own anim on carrier) | Saturn (14580) | closest | 68 | Asset-verified |
| BRUTUS BEEFCAKE | 228 | taunt 93 - Hip shake Hulkster ear (8770) | Taunt 017 (own anim on carrier) | Taunt 017 (15030) | exact |  | Asset-verified |
| BRUTUS BEEFCAKE | 229 | taunt 58 - arms out - beckon (8420) | Angle 01 (own anim on carrier) | Taunt 136 (10410) | exact |  | Asset-verified |
| BRUTUS BEEFCAKE | 231 | taunt 21 - watch the hair (9280) | Austin (own anim on carrier) | Taunt 021 (11210) | closest | 100 | Asset-verified |
| BRUTUS BEEFCAKE | 232 | taunt 13 - pump fist 5 times (9340) | Austin (own anim on carrier) | Taunt 010 (11260) | exact |  | Asset-verified |
| BRUTUS BEEFCAKE | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| BRUTUS BEEFCAKE | 234 | taunt 08 (12860) | HBK (identical) | HBK (11400) | exact |  | Asset-verified |
| BRUTUS BEEFCAKE | 235 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| JAKE THE SNAKE ROBERTS | 227 | taunt 122 - come on - 1 hand (9060) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | exact |  | Asset-verified |
| JAKE THE SNAKE ROBERTS | 228 | taunt 106 - Misawa nose (8900) | Angle 01 (own anim on carrier) | Taunt 078 (9830) | exact |  | Asset-verified |
| JAKE THE SNAKE ROBERTS | 229 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| JAKE THE SNAKE ROBERTS | 230 | taunt 31 - World Tour rage (12500) | Angle 01 (own anim on carrier) | Saturn (14580) | closest | 66 | Asset-verified |
| JAKE THE SNAKE ROBERTS | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| JAKE THE SNAKE ROBERTS | 232 | taunt 03 - DDP slouch (12720) | Guerrero (own anim on carrier) | Guerrero (15860) | closest | 100 | Asset-verified |
| JAKE THE SNAKE ROBERTS | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| JAKE THE SNAKE ROBERTS | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| JAKE THE SNAKE ROBERTS | 235 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 227 | taunt 42 - Dr. Death run (8260) | Angle 01 (own anim on carrier) | Taunt 011 (14970) | closest | 68 | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 228 | @OS@Oi@Od (11850) | Taunt 031 (own anim on carrier) | Taunt 031 (15170) | exact |  | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 229 | taunt 55 - liger martial arts pose (8390) | Angle 01 (own anim on carrier) | Taunt 132 (10370) | exact |  | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 230 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 231 | taunt 22 - Liger chops (9290) | Austin (own anim on carrier) | Taunt 018 (11180) | closest | 100 | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RICKY THE DRAGON STEAMBOAT | 235 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| BIG BOSSMAN | 227 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| BIG BOSSMAN | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| BIG BOSSMAN | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| BIG BOSSMAN | 230 | taunt 124 - kamehameha (9080) | Angle 01 (own anim on carrier) | Taunt 130 (10350) | closest | 65 | Asset-verified |
| BIG BOSSMAN | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BIG BOSSMAN | 232 | taunt 05 - sit and pump fist (12740) | Austin (own anim on carrier) | Taunt 011 (11270) | closest | 64 | Asset-verified |
| BIG BOSSMAN | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| BIG BOSSMAN | 234 | taunt 04 (12820) | HBK (own anim on carrier) | Taunt 009 (15980) | exact |  | Asset-verified |
| BIG BOSSMAN | 235 | taunt 16 - beat chest - fist on palm (12350) | Taunt 043 (identical) | Taunt 043 (15290) | exact |  | Asset-verified |
| AKEEM | 227 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| AKEEM | 228 | Godfather 01 - train (11900) | Angle 01 (own anim on carrier) | Godfather 01 (14370) | exact |  | Asset-verified |
| AKEEM | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| AKEEM | 230 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| AKEEM | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| AKEEM | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| AKEEM | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| AKEEM | 234 | taunt 08 (12860) | HBK (identical) | HBK (11400) | exact |  | Asset-verified |
| AKEEM | 235 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| TYPHOON | 227 | taunt 83 - fist out tense up (8670) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | exact |  | Asset-verified |
| TYPHOON | 228 | taunt 44 - beckon crowd - flex (8280) | Angle 01 (own anim on carrier) | Taunt 085 (9900) | exact |  | Asset-verified |
| TYPHOON | 229 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| TYPHOON | 230 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| TYPHOON | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| TYPHOON | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| TYPHOON | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| TYPHOON | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| TYPHOON | 235 | taunt 83 - fist out tense up (8670) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | exact |  | Asset-verified |
| MACHO MAN RANDY SAVAGE | 227 | taunt 18 - applaud opponent (12370) | Angle 01 (own anim on carrier) | Taunt 045 (15310) | closest | 65 | Asset-verified |
| MACHO MAN RANDY SAVAGE | 228 | taunt 19 - don't boo me (12380) | Angle 01 (own anim on carrier) | Taunt 069 (9740) | closest | 63 | Asset-verified |
| MACHO MAN RANDY SAVAGE | 229 | taunt 10 - Macho (12290) | Taunt 033 (identical) | Taunt 033 (15190) | exact |  | Asset-verified |
| MACHO MAN RANDY SAVAGE | 230 | taunt 20 - nWo point - tap (12390) | Angle 01 (own anim on carrier) | Taunt 202 (11070) | closest | 66 | Asset-verified |
| MACHO MAN RANDY SAVAGE | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| MACHO MAN RANDY SAVAGE | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| MACHO MAN RANDY SAVAGE | 233 | taunt 07 - Macho Man (9420) | Taunt 009 (identical) | Taunt 009 (11390) | exact |  | Asset-verified |
| MACHO MAN RANDY SAVAGE | 234 | taunt 01 (12790) | X-Pac (identical) | X-Pac (11430) | exact |  | Asset-verified |
| MACHO MAN RANDY SAVAGE | 235 | taunt 28 - walk back - slash neck (12470) | Taunt 058 (own anim on carrier) | Taunt 058 (15440) | exact |  | Asset-verified |
| RAVISHING RICK RUDE | 227 | taunt 84 - Rude swivel (8680) | Angle 01 (own anim on carrier) | Taunt 076 (9810) | exact |  | Asset-verified |
| RAVISHING RICK RUDE | 228 | taunt 32 - Oh, you (12510) | Angle 01 (own anim on carrier) | Taunt 063 (15490) | exact |  | Asset-verified |
| RAVISHING RICK RUDE | 229 | Meat 01 - look at my body (11960) | Taunt 007 (identical) | Taunt 007 (14930) | exact |  | Asset-verified |
| RAVISHING RICK RUDE | 231 | taunt 21 - watch the hair (9280) | Austin (own anim on carrier) | Taunt 021 (11210) | closest | 100 | Asset-verified |
| RAVISHING RICK RUDE | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| RAVISHING RICK RUDE | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| RAVISHING RICK RUDE | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RAVISHING RICK RUDE | 235 | taunt 84 - Rude swivel (8680) | Angle 01 (own anim on carrier) | Taunt 076 (9810) | exact |  | Asset-verified |
| HONKY TONK MAN | 227 | taunt 94 - slap hands (8780) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | closest | 68 | Asset-verified |
| HONKY TONK MAN | 228 | Godfather 01 - train (11900) | Angle 01 (own anim on carrier) | Godfather 01 (14370) | exact |  | Asset-verified |
| HONKY TONK MAN | 229 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| HONKY TONK MAN | 230 | taunt 91 - Onita crowd point (8750) | Angle 01 (own anim on carrier) | Taunt 012 (14980) | closest | 68 | Asset-verified |
| HONKY TONK MAN | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| HONKY TONK MAN | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| HONKY TONK MAN | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| HONKY TONK MAN | 234 | taunt 04 (12820) | HBK (own anim on carrier) | Taunt 009 (15980) | exact |  | Asset-verified |
| HONKY TONK MAN | 235 | taunt 91 - Onita crowd point (8750) | Angle 01 (own anim on carrier) | Taunt 012 (14980) | closest | 68 | Asset-verified |
| MR. PERFECT | 227 | taunt 12 - nWo point (12310) | Angle 01 (own anim on carrier) | Mankind (14470) | closest | 65 | Asset-verified |
| MR. PERFECT | 228 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| MR. PERFECT | 229 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| MR. PERFECT | 230 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| MR. PERFECT | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| MR. PERFECT | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| MR. PERFECT | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| MR. PERFECT | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| MR. PERFECT | 235 | taunt 12 - nWo point (12310) | Angle 01 (own anim on carrier) | Mankind (14470) | closest | 65 | Asset-verified |
| TULLY BLANCHARD | 227 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| TULLY BLANCHARD | 228 | taunt 39 - loosen waist (8230) | Angle 01 (own anim on carrier) | Taunt 069 (9740) | exact |  | Asset-verified |
| TULLY BLANCHARD | 229 | taunt 122 - come on - 1 hand (9060) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | exact |  | Asset-verified |
| TULLY BLANCHARD | 230 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| TULLY BLANCHARD | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| TULLY BLANCHARD | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| TULLY BLANCHARD | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| TULLY BLANCHARD | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| TULLY BLANCHARD | 235 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| ARN ANDERSON | 227 | taunt 25 - heavy neck slash (12440) | Benoit (own anim on carrier) | Benoit (14220) | exact |  | Asset-verified |
| ARN ANDERSON | 228 | taunt 122 - come on - 1 hand (9060) | Angle 01 (own anim on carrier) | Taunt 152 (10570) | exact |  | Asset-verified |
| ARN ANDERSON | 229 | taunt 83 - fist out tense up (8670) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | exact |  | Asset-verified |
| ARN ANDERSON | 230 | taunt 30 - It's over!!! (12490) | Taunt 015 (own anim on carrier) | Taunt 015 (15010) | exact |  | Asset-verified |
| ARN ANDERSON | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| ARN ANDERSON | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| ARN ANDERSON | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| ARN ANDERSON | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| ARN ANDERSON | 235 | taunt 25 - heavy neck slash (12440) | Benoit (own anim on carrier) | Benoit (14220) | exact |  | Asset-verified |
| KOKO B. WARE | 228 | taunt 77 - martial arts flex (8610) | Angle 01 (own anim on carrier) | Taunt 083 (9880) | closest | 66 | Asset-verified |
| KOKO B. WARE | 229 | taunt 78 - martial arts shuffle hands (8620) | Angle 01 (own anim on carrier) | Taunt 068 (9730) | closest | 65 | Asset-verified |
| KOKO B. WARE | 231 | taunt 12 - elbow back (9190) | Austin (own anim on carrier) | Taunt 014 (11140) | exact |  | Asset-verified |
| KOKO B. WARE | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| KOKO B. WARE | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| KOKO B. WARE | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| THE IRON SHEIK | 228 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| THE IRON SHEIK | 229 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| THE IRON SHEIK | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| THE IRON SHEIK | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| THE IRON SHEIK | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| THE IRON SHEIK | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| THE IRON SHEIK | 235 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| BUSHWHACKER LUKE | 227 | taunt 07 - Goldberg (12260) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | closest | 66 | Asset-verified |
| BUSHWHACKER LUKE | 228 | taunt 50 - Fuyuki stomp (8340) | Angle 01 (own anim on carrier) | Taunt 127 (10320) | exact |  | Asset-verified |
| BUSHWHACKER LUKE | 229 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| BUSHWHACKER LUKE | 230 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| BUSHWHACKER LUKE | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BUSHWHACKER LUKE | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| BUSHWHACKER LUKE | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| BUSHWHACKER LUKE | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| BUSHWHACKER LUKE | 235 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| BUSHWHACKER BUTCH | 227 | taunt 07 - Goldberg (12260) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | closest | 66 | Asset-verified |
| BUSHWHACKER BUTCH | 228 | taunt 50 - Fuyuki stomp (8340) | Angle 01 (own anim on carrier) | Taunt 127 (10320) | exact |  | Asset-verified |
| BUSHWHACKER BUTCH | 229 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| BUSHWHACKER BUTCH | 230 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| BUSHWHACKER BUTCH | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BUSHWHACKER BUTCH | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| BUSHWHACKER BUTCH | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| BUSHWHACKER BUTCH | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| BUSHWHACKER BUTCH | 235 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| VIRGIL | 227 | D'Lo Brown - shake head (11890) | Angle 01 (own anim on carrier) | Taunt 125 (10300) | closest | 65 | Asset-verified |
| VIRGIL | 228 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| VIRGIL | 229 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| VIRGIL | 230 | Godfather 02 - train jog (11910) | Angle 01 (own anim on carrier) | Taunt 039 (15250) | closest | 69 | Asset-verified |
| VIRGIL | 231 | taunt 15 - slap mat (9220) | Austin (own anim on carrier) | Taunt 017 (11170) | exact |  | Asset-verified |
| VIRGIL | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| VIRGIL | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| VIRGIL | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| VIRGIL | 235 | Chyna - crossed arms (11830) | Angle 01 (own anim on carrier) | Chyna 01 (14260) | exact |  | Asset-verified |
| JIM NEIDHART | 228 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| JIM NEIDHART | 229 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| JIM NEIDHART | 230 | taunt 113 - No Respect pose (8970) | Angle 01 (own anim on carrier) | Taunt 042 (15280) | closest | 67 | Asset-verified |
| JIM NEIDHART | 231 | taunt 01 - squatting (12560) | Buh Buh (identical) | Buh Buh (15600) | exact |  | Asset-verified |
| JIM NEIDHART | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| JIM NEIDHART | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| JIM NEIDHART | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| JIM NEIDHART | 235 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| BRET HART | 227 | taunt 06 - Bret (12250) | Taunt 027 (own anim on carrier) | Taunt 027 (15130) | exact |  | Asset-verified |
| BRET HART | 228 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| BRET HART | 229 | The Rock - get up! (12100) | Angle 01 (own anim on carrier) | Taunt 179 (10840) | exact |  | Asset-verified |
| BRET HART | 230 | taunt 51 - arms out - take it in (8350) | Angle 01 (own anim on carrier) | Taunt 128 (10330) | exact |  | Asset-verified |
| BRET HART | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BRET HART | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| BRET HART | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| BRET HART | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| BRET HART | 235 | taunt 06 - Bret (12250) | Taunt 027 (own anim on carrier) | Taunt 027 (15130) | exact |  | Asset-verified |
| CRUSH | 227 | taunt 22 - beat chest heavy (12410) | Taunt 049 (identical) | Taunt 049 (15350) | exact |  | Asset-verified |
| CRUSH | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| CRUSH | 229 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| CRUSH | 230 | taunt 30 - It's over!!! (12490) | Taunt 015 (own anim on carrier) | Taunt 015 (15010) | exact |  | Asset-verified |
| CRUSH | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| CRUSH | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| CRUSH | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| CRUSH | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| CRUSH | 235 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| AX | 227 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| AX | 228 | taunt 75 - slash throat - look out (8590) | Angle 01 (own anim on carrier) | Taunt 102 (10070) | exact |  | Asset-verified |
| AX | 229 | taunt 61 - arms back to crowd (8450) | Angle 01 (own anim on carrier) | Taunt 168 (10730) | exact |  | Asset-verified |
| AX | 230 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| AX | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| AX | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| AX | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| AX | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| AX | 235 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| SMASH | 227 | taunt 35 - spin arm - slash neck (8190) | Angle 01 (own anim on carrier) | Taunt 185 (10900) | exact |  | Asset-verified |
| SMASH | 228 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| SMASH | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| SMASH | 230 | taunt 76 - Funkin crazy (8600) | Angle 01 (own anim on carrier) | Taunt 104 (10090) | exact |  | Asset-verified |
| SMASH | 231 | taunt 12 - elbow back (9190) | Austin (own anim on carrier) | Taunt 014 (11140) | exact |  | Asset-verified |
| SMASH | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| SMASH | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| SMASH | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| SMASH | 235 | taunt 76 - Funkin crazy (8600) | Angle 01 (own anim on carrier) | Taunt 104 (10090) | exact |  | Asset-verified |
| HAKU | 227 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| HAKU | 228 | @OS@Oi@Od (11850) | Taunt 031 (own anim on carrier) | Taunt 031 (15170) | exact |  | Asset-verified |
| HAKU | 229 | taunt 52 - quick martial arts pose (8360) | Taunt 001 (identical) | Taunt 001 (14870) | exact |  | Asset-verified |
| HAKU | 230 | taunt 34 - tense up (8180) | Angle 01 (own anim on carrier) | Taunt 113 (10180) | exact |  | Asset-verified |
| HAKU | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| HAKU | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| HAKU | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| HAKU | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| HAKU | 235 | @OS@Oi@Od (11850) | Taunt 031 (own anim on carrier) | Taunt 031 (15170) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 227 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 228 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 229 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 230 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| DAVEY BOY SMITH | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| DAVEY BOY SMITH | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| DAVEY BOY SMITH | 235 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| ANDRE THE GIANT | 227 | Shane McMahon 01 - cut it out (12010) | Angle 01 (own anim on carrier) | Taunt 045 (15310) | closest | 68 | Asset-verified |
| ANDRE THE GIANT | 228 | taunt 71 - rotate arm once (8550) | Angle 01 (own anim on carrier) | Taunt 073 (9780) | exact |  | Asset-verified |
| ANDRE THE GIANT | 229 | taunt 105 - stretch waist (8890) | Angle 01 (own anim on carrier) | Taunt 201 (11060) | exact |  | Asset-verified |
| ANDRE THE GIANT | 230 | Shane McMahon 02 - crane pose (12020) | Angle 01 (own anim on carrier) | Taunt 053 (15390) | closest | 66 | Asset-verified |
| ANDRE THE GIANT | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| ANDRE THE GIANT | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| ANDRE THE GIANT | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| ANDRE THE GIANT | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| ANDRE THE GIANT | 235 | taunt 37 - power up (8210) | Angle 01 (own anim on carrier) | Taunt 124 (10290) | exact |  | Asset-verified |
| PAUL ROMA | 227 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| PAUL ROMA | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| PAUL ROMA | 229 | taunt 83 - fist out tense up (8670) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | exact |  | Asset-verified |
| PAUL ROMA | 230 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| PAUL ROMA | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| PAUL ROMA | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| PAUL ROMA | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| PAUL ROMA | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| PAUL ROMA | 235 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| HERCULES | 227 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| HERCULES | 228 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| HERCULES | 229 | taunt 130 - quick karate heat action (9140) | Angle 01 (own anim on carrier) | Taunt 103 (10080) | exact |  | Asset-verified |
| HERCULES | 230 | taunt 23 - break it (12420) | Angle 01 (own anim on carrier) | Taunt 083 (9880) | exact |  | Asset-verified |
| HERCULES | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| HERCULES | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| HERCULES | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| HERCULES | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| HERCULES | 235 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| SHAWN MICHAELS | 227 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| SHAWN MICHAELS | 228 | taunt 65 - Tiger dance (8490) | HBK 02 (own anim on carrier) | HBK 02 (14690) | exact |  | Asset-verified |
| SHAWN MICHAELS | 229 | taunt 33 - clap - it's over (8170) | Angle 01 (own anim on carrier) | Taunt 100 (10050) | exact |  | Asset-verified |
| SHAWN MICHAELS | 230 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| SHAWN MICHAELS | 231 | taunt 09 - kip up (12640) | Scotty (own anim on carrier) | Scotty (15680) | closest | 100 | Asset-verified |
| SHAWN MICHAELS | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| SHAWN MICHAELS | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| SHAWN MICHAELS | 234 | taunt 08 (12860) | HBK (identical) | HBK (11400) | exact |  | Asset-verified |
| SHAWN MICHAELS | 235 | taunt 65 - Tiger dance (8490) | HBK 02 (own anim on carrier) | HBK 02 (14690) | exact |  | Asset-verified |
| MARTY JANETTY | 227 | taunt 33 - clap - it's over (8170) | Angle 01 (own anim on carrier) | Taunt 100 (10050) | exact |  | Asset-verified |
| MARTY JANETTY | 228 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| MARTY JANETTY | 229 | taunt 65 - Tiger dance (8490) | HBK 02 (own anim on carrier) | HBK 02 (14690) | exact |  | Asset-verified |
| MARTY JANETTY | 230 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| MARTY JANETTY | 231 | X-Pac - repeated arms back (12550) | X-Pac (identical) | X-Pac (15700) | exact |  | Asset-verified |
| MARTY JANETTY | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| MARTY JANETTY | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| MARTY JANETTY | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| MARTY JANETTY | 235 | taunt 65 - Tiger dance (8490) | HBK 02 (own anim on carrier) | HBK 02 (14690) | exact |  | Asset-verified |
| BARBARIAN | 227 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| BARBARIAN | 228 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| BARBARIAN | 229 | taunt 22 - beat chest heavy (12410) | Taunt 049 (identical) | Taunt 049 (15350) | exact |  | Asset-verified |
| BARBARIAN | 230 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| BARBARIAN | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| BARBARIAN | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| BARBARIAN | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| BARBARIAN | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| BARBARIAN | 235 | taunt 22 - beat chest heavy (12410) | Taunt 049 (identical) | Taunt 049 (15350) | exact |  | Asset-verified |
| WARLORD | 227 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| WARLORD | 228 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| WARLORD | 229 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| WARLORD | 230 | taunt 51 - arms out - take it in (8350) | Angle 01 (own anim on carrier) | Taunt 128 (10330) | exact |  | Asset-verified |
| WARLORD | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| WARLORD | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| WARLORD | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| WARLORD | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| WARLORD | 235 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| RAZOR RAMON | 227 | taunt 26 - power pose jump (12450) | Angle 01 (own anim on carrier) | Sexay 02 (14630) | closest | 66 | Asset-verified |
| RAZOR RAMON | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| RAZOR RAMON | 229 | taunt 92 - No Respect dance (8760) | Angle 01 (own anim on carrier) | Taunt 201 (11060) | closest | 72 | Asset-verified |
| RAZOR RAMON | 230 | taunt 30 - It's over!!! (12490) | Taunt 015 (own anim on carrier) | Taunt 015 (15010) | exact |  | Asset-verified |
| RAZOR RAMON | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| RAZOR RAMON | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| RAZOR RAMON | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| RAZOR RAMON | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RAZOR RAMON | 235 | taunt 30 - It's over!!! (12490) | Taunt 015 (own anim on carrier) | Taunt 015 (15010) | exact |  | Asset-verified |
| RICK STEINER | 227 | taunt 101 - dancing shuffle (8850) | Angle 01 (own anim on carrier) | Taunt 026 (15120) | exact |  | Asset-verified |
| RICK STEINER | 228 | taunt 100 - Brody arm - bark (8840) | Angle 01 (own anim on carrier) | Taunt 184 (10890) | exact |  | Asset-verified |
| RICK STEINER | 229 | taunt 34 - tense up (8180) | Angle 01 (own anim on carrier) | Taunt 113 (10180) | exact |  | Asset-verified |
| RICK STEINER | 230 | taunt 09 - Hulkster ear (12280) | Taunt 050 (own anim on carrier) | Taunt 050 (15360) | exact |  | Asset-verified |
| RICK STEINER | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| RICK STEINER | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| RICK STEINER | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| RICK STEINER | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RICK STEINER | 235 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| SCOTT STEINER | 227 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| SCOTT STEINER | 228 | taunt 44 - beckon crowd - flex (8280) | Angle 01 (own anim on carrier) | Taunt 085 (9900) | exact |  | Asset-verified |
| SCOTT STEINER | 229 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |
| SCOTT STEINER | 230 | taunt 61 - arms back to crowd (8450) | Angle 01 (own anim on carrier) | Taunt 168 (10730) | exact |  | Asset-verified |
| SCOTT STEINER | 231 | taunt 12 - elbow back (9190) | Austin (own anim on carrier) | Taunt 014 (11140) | exact |  | Asset-verified |
| SCOTT STEINER | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| SCOTT STEINER | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| SCOTT STEINER | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| SCOTT STEINER | 235 | taunt 44 - beckon crowd - flex (8280) | Angle 01 (own anim on carrier) | Taunt 085 (9900) | exact |  | Asset-verified |
| ZEUS | 227 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| ZEUS | 228 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| ZEUS | 229 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| ZEUS | 230 | taunt 51 - arms out - take it in (8350) | Angle 01 (own anim on carrier) | Taunt 128 (10330) | exact |  | Asset-verified |
| ZEUS | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| ZEUS | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| ZEUS | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| ZEUS | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| ZEUS | 235 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| KAMALA | 228 | taunt 76 - Funkin crazy (8600) | Angle 01 (own anim on carrier) | Taunt 104 (10090) | exact |  | Asset-verified |
| KAMALA | 229 | taunt 127 - jump and rage (9110) | Taunt 005 (identical) | Taunt 005 (14910) | exact |  | Asset-verified |
| KAMALA | 230 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| KAMALA | 231 | taunt 14 - excited victory (9210) | Austin (own anim on carrier) | Taunt 016 (11160) | exact |  | Asset-verified |
| KAMALA | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| KAMALA | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| KAMALA | 234 | taunt 11 (9460) | Taunt 006 (own anim on carrier) | Taunt 006 (11490) | closest | 100 | Asset-verified |
| KAMALA | 235 | taunt 107 - Kamala (8910) | Angle 01 (own anim on carrier) | Taunt 097 (10020) | exact |  | Asset-verified |
| PAPA SHANGO | 227 | Val Venis 01 - shake off hands (12130) | Venis 01 (identical) | Venis 01 (14770) | exact |  | Asset-verified |
| PAPA SHANGO | 228 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| PAPA SHANGO | 229 | taunt 64 (8480) | Angle 01 (own anim on carrier) | Taunt 172 (10770) | exact |  | Asset-verified |
| PAPA SHANGO | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| PAPA SHANGO | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| PAPA SHANGO | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| PAPA SHANGO | 234 | taunt 09 (12870) | HBK (own anim on carrier) | Taunt 012 (16010) | closest | 100 | Asset-verified |
| PAPA SHANGO | 235 | Val Venis 01 - shake off hands (12130) | Venis 01 (identical) | Venis 01 (14770) | exact |  | Asset-verified |
| MR. FUJI | 227 | taunt 72 - arm pose - bow (8560) | Angle 01 (own anim on carrier) | Taunt 186 (10910) | exact |  | Asset-verified |
| MR. FUJI | 228 | taunt 68 - slash throat - thumbs down (8520) | Angle 01 (own anim on carrier) | Taunt 192 (10970) | exact |  | Asset-verified |
| MR. FUJI | 229 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| MR. FUJI | 230 | taunt 53 - shake head - adjust tights (8370) | Angle 01 (own anim on carrier) | Taunt 202 (11070) | exact |  | Asset-verified |
| MR. FUJI | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| MR. FUJI | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| MR. FUJI | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| MR. FUJI | 234 | taunt 09 (12870) | HBK (own anim on carrier) | Taunt 012 (16010) | closest | 100 | Asset-verified |
| MR. FUJI | 235 | taunt 72 - arm pose - bow (8560) | Angle 01 (own anim on carrier) | Taunt 186 (10910) | exact |  | Asset-verified |
| THE MOUNTIE | 227 | taunt 16 - beat chest - fist on palm (12350) | Taunt 043 (identical) | Taunt 043 (15290) | exact |  | Asset-verified |
| THE MOUNTIE | 228 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| THE MOUNTIE | 229 | taunt 38 - sneaky wrist check (8220) | Angle 01 (own anim on carrier) | Taunt 068 (9730) | exact |  | Asset-verified |
| THE MOUNTIE | 230 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| THE MOUNTIE | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| THE MOUNTIE | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| THE MOUNTIE | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| THE MOUNTIE | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| THE MOUNTIE | 235 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| BOBBY HEENAN | 227 | taunt 108 - no-no (8920) | Angle 01 (own anim on carrier) | Taunt 122 (10270) | exact |  | Asset-verified |
| BOBBY HEENAN | 228 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| BOBBY HEENAN | 229 | taunt 32 - Oh, you (12510) | Angle 01 (own anim on carrier) | Taunt 063 (15490) | exact |  | Asset-verified |
| BOBBY HEENAN | 230 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| BOBBY HEENAN | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| BOBBY HEENAN | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| BOBBY HEENAN | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| BOBBY HEENAN | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| BOBBY HEENAN | 235 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| GREG VALENTINE | 227 | taunt 38 - sneaky wrist check (8220) | Angle 01 (own anim on carrier) | Taunt 068 (9730) | exact |  | Asset-verified |
| GREG VALENTINE | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| GREG VALENTINE | 229 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| GREG VALENTINE | 230 | taunt 73 - pray (8570) | Angle 01 (own anim on carrier) | Taunt 042 (15280) | closest | 68 | Asset-verified |
| GREG VALENTINE | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| GREG VALENTINE | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| GREG VALENTINE | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| GREG VALENTINE | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| GREG VALENTINE | 235 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| OWEN HART | 227 | taunt 98 - clap - beckon (8820) | Angle 01 (own anim on carrier) | Taunt 188 (10930) | exact |  | Asset-verified |
| OWEN HART | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| OWEN HART | 229 | taunt 61 - arms back to crowd (8450) | Angle 01 (own anim on carrier) | Taunt 168 (10730) | exact |  | Asset-verified |
| OWEN HART | 230 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| OWEN HART | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| OWEN HART | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| OWEN HART | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| OWEN HART | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| OWEN HART | 235 | taunt 115 - World Tour arms up (8990) | Angle 01 (own anim on carrier) | Taunt 161 (10660) | exact |  | Asset-verified |
| TEXAS TORNADO | 228 | taunt 44 - beckon crowd - flex (8280) | Angle 01 (own anim on carrier) | Taunt 085 (9900) | exact |  | Asset-verified |
| TEXAS TORNADO | 229 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |
| TEXAS TORNADO | 231 | X-Pac - repeated arms back (12550) | X-Pac (identical) | X-Pac (15700) | exact |  | Asset-verified |
| TEXAS TORNADO | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| TEXAS TORNADO | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| TEXAS TORNADO | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| TEXAS TORNADO | 235 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| TITO SANTANA | 227 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| TITO SANTANA | 228 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| TITO SANTANA | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| TITO SANTANA | 230 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| TITO SANTANA | 231 | taunt 03 - lariat call (12580) | Austin (own anim on carrier) | Taunt 010 (11100) | closest | 100 | Asset-verified |
| TITO SANTANA | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| TITO SANTANA | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| TITO SANTANA | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| TITO SANTANA | 235 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| RICK MARTEL | 227 | Meat 01 - look at my body (11960) | Taunt 007 (identical) | Taunt 007 (14930) | exact |  | Asset-verified |
| RICK MARTEL | 228 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| RICK MARTEL | 229 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| RICK MARTEL | 230 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| RICK MARTEL | 231 | taunt 18 - beg for mercy (9250) | Austin (own anim on carrier) | Taunt 019 (11190) | exact |  | Asset-verified |
| RICK MARTEL | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| RICK MARTEL | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| RICK MARTEL | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RICK MARTEL | 235 | taunt 02 - back off (12210) | Vince 02 (own anim on carrier) | Vince 02 (14800) | exact |  | Asset-verified |
| BAD NEWS BROWN | 227 | taunt 16 - beat chest - fist on palm (12350) | Taunt 043 (identical) | Taunt 043 (15290) | exact |  | Asset-verified |
| BAD NEWS BROWN | 228 | taunt 34 - tense up (8180) | Angle 01 (own anim on carrier) | Taunt 113 (10180) | exact |  | Asset-verified |
| BAD NEWS BROWN | 229 | taunt 38 - sneaky wrist check (8220) | Angle 01 (own anim on carrier) | Taunt 068 (9730) | exact |  | Asset-verified |
| BAD NEWS BROWN | 230 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| BAD NEWS BROWN | 231 | taunt 07 - slash throat (12620) | Benoit (own anim on carrier) | Benoit (15590) | closest | 100 | Asset-verified |
| BAD NEWS BROWN | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| BAD NEWS BROWN | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| BAD NEWS BROWN | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| BAD NEWS BROWN | 235 | taunt 16 - beat chest - fist on palm (12350) | Taunt 043 (identical) | Taunt 043 (15290) | exact |  | Asset-verified |
| DUSTY RHODES | 227 | Big Show 02 - chokeslam (11780) | Angle 01 (own anim on carrier) | Mankind (14470) | closest | 66 | Asset-verified |
| DUSTY RHODES | 228 | Godfather 01 - train (11900) | Angle 01 (own anim on carrier) | Godfather 01 (14370) | exact |  | Asset-verified |
| DUSTY RHODES | 229 | @OHulkster 3 Flex (11800) | Angle 01 (own anim on carrier) | Saturn (14580) | closest | 66 | Asset-verified |
| DUSTY RHODES | 230 | Brian Christopher 1 - cabbage patch (11790) | Angle 01 (own anim on carrier) | Taunt 010 (14960) | closest | 65 | Asset-verified |
| DUSTY RHODES | 231 | taunt 12 - elbow back (9190) | Austin (own anim on carrier) | Taunt 014 (11140) | exact |  | Asset-verified |
| DUSTY RHODES | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| DUSTY RHODES | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| DUSTY RHODES | 234 | taunt 12 (9470) | Taunt 004 (own anim on carrier) | Taunt 004 (11470) | closest | 100 | Asset-verified |
| DUSTY RHODES | 235 | Cactus Jack - Bang! Bang! (11810) | Angle 01 (own anim on carrier) | Taunt 053 (15390) | closest | 58 | Asset-verified |
| DINO BRAVO | 227 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |
| DINO BRAVO | 228 | taunt 44 - beckon crowd - flex (8280) | Angle 01 (own anim on carrier) | Taunt 085 (9900) | exact |  | Asset-verified |
| DINO BRAVO | 229 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| DINO BRAVO | 230 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| DINO BRAVO | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| DINO BRAVO | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| DINO BRAVO | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| DINO BRAVO | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| DINO BRAVO | 235 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| BAM BAM BIGELOW | 227 | taunt 63 - fight pose shuffle - step (8470) | Angle 01 (own anim on carrier) | Godfather 01 (14370) | closest | 63 | Asset-verified |
| BAM BAM BIGELOW | 228 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| BAM BAM BIGELOW | 229 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| BAM BAM BIGELOW | 230 | taunt 14 - Nash chop (12330) | Angle 01 (own anim on carrier) | Taunt 148 (10530) | closest | 64 | Asset-verified |
| BAM BAM BIGELOW | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| BAM BAM BIGELOW | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| BAM BAM BIGELOW | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| BAM BAM BIGELOW | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| BAM BAM BIGELOW | 235 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| PAUL ORNDORFF | 227 | Kane 02 - slow throat slash (11940) | Angle 01 (own anim on carrier) | Taunt 053 (15390) | closest | 65 | Asset-verified |
| PAUL ORNDORFF | 228 | taunt 13 - kiss bicep (12320) | Taunt 037 (own anim on carrier) | Taunt 037 (15230) | exact |  | Asset-verified |
| PAUL ORNDORFF | 229 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| PAUL ORNDORFF | 230 | Val Venis 2 - creepy hand pervert (12140) | Angle 01 (own anim on carrier) | Sexay 02 (14630) | closest | 67 | Asset-verified |
| PAUL ORNDORFF | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| PAUL ORNDORFF | 232 | taunt 10 - both arms up (9310) | Austin (own anim on carrier) | Taunt 008 (11240) | closest | 100 | Asset-verified |
| PAUL ORNDORFF | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| PAUL ORNDORFF | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| PAUL ORNDORFF | 235 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| JIMMY SNUKA | 229 | taunt 117 - Kim DDP sign (9010) | Angle 01 (own anim on carrier) | Taunt 045 (15310) | closest | 69 | Asset-verified |
| JIMMY SNUKA | 230 | taunt 118 - big boy pose (9020) | Angle 01 (own anim on carrier) | Taunt 053 (15390) | closest | 65 | Asset-verified |
| JIMMY SNUKA | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| JIMMY SNUKA | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| JIMMY SNUKA | 233 | taunt 03 - pray (9380) | Venis (own anim on carrier) | Taunt 007 (11370) | closest | 89 | Asset-verified |
| JIMMY SNUKA | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| NIKOLAI VOLKOV | 228 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| NIKOLAI VOLKOV | 229 | taunt 102 - up yours - adjust tights (8860) | Angle 01 (own anim on carrier) | Taunt 171 (10760) | exact |  | Asset-verified |
| NIKOLAI VOLKOV | 230 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| NIKOLAI VOLKOV | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| NIKOLAI VOLKOV | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| NIKOLAI VOLKOV | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| NIKOLAI VOLKOV | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| NIKOLAI VOLKOV | 235 | taunt 125 - salute and bow (9090) | Angle 01 (own anim on carrier) | Taunt 198 (11030) | exact |  | Asset-verified |
| JIM BRUNZELL | 227 | taunt 58 - arms out - beckon (8420) | Angle 01 (own anim on carrier) | Taunt 136 (10410) | exact |  | Asset-verified |
| JIM BRUNZELL | 228 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |
| JIM BRUNZELL | 229 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| JIM BRUNZELL | 230 | taunt 83 - fist out tense up (8670) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | exact |  | Asset-verified |
| JIM BRUNZELL | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| JIM BRUNZELL | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| JIM BRUNZELL | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| JIM BRUNZELL | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| JIM BRUNZELL | 235 | taunt 33 - clap - it's over (8170) | Angle 01 (own anim on carrier) | Taunt 100 (10050) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 227 | taunt 97 - flex and turn (8810) | Angle 01 (own anim on carrier) | Taunt 086 (9910) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 229 | taunt 59 - guts pose (8430) | Angle 01 (own anim on carrier) | Taunt 072 (9770) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 230 | taunt 86 - flex - thumbs down (8700) | Angle 01 (own anim on carrier) | Taunt 092 (9970) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| MR.USA TONY ATLAS | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| MR.USA TONY ATLAS | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| MR.USA TONY ATLAS | 235 | taunt 127 - jump and rage (9110) | Taunt 005 (identical) | Taunt 005 (14910) | exact |  | Asset-verified |
| ROCKY JOHNSON | 227 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| ROCKY JOHNSON | 228 | taunt 48 - hop forward and back (8320) | Angle 01 (own anim on carrier) | Taunt 155 (10600) | exact |  | Asset-verified |
| ROCKY JOHNSON | 229 | taunt 43 - jog in place (8270) | Angle 01 (own anim on carrier) | Taunt 159 (10640) | exact |  | Asset-verified |
| ROCKY JOHNSON | 230 | The Rock - get up! (12100) | Angle 01 (own anim on carrier) | Taunt 179 (10840) | exact |  | Asset-verified |
| ROCKY JOHNSON | 231 | taunt 13 - muscle pose (9200) | Taunt 001 (identical) | Taunt 001 (15710) | exact |  | Asset-verified |
| ROCKY JOHNSON | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| ROCKY JOHNSON | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| ROCKY JOHNSON | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| ROCKY JOHNSON | 235 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| HILLBILLY JIM | 229 | taunt 15 - get hyped (12340) | Jericho 02 (own anim on carrier) | Jericho 02 (14420) | exact |  | Asset-verified |
| HILLBILLY JIM | 231 | taunt 16 - arms back (9230) | Austin (own anim on carrier) | Taunt 011 (11110) | exact |  | Asset-verified |
| HILLBILLY JIM | 232 | taunt 13 - pump fist 5 times (9340) | Austin (own anim on carrier) | Taunt 010 (11260) | exact |  | Asset-verified |
| HILLBILLY JIM | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| HILLBILLY JIM | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| AFA | 227 | taunt 76 - Funkin crazy (8600) | Angle 01 (own anim on carrier) | Taunt 104 (10090) | exact |  | Asset-verified |
| AFA | 228 | taunt 51 - arms out - take it in (8350) | Angle 01 (own anim on carrier) | Taunt 128 (10330) | exact |  | Asset-verified |
| AFA | 229 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| AFA | 230 | taunt 68 - slash throat - thumbs down (8520) | Angle 01 (own anim on carrier) | Taunt 192 (10970) | exact |  | Asset-verified |
| AFA | 231 | Edge - slide - intense pose (12520) | Edge (identical) | Edge (15630) | exact |  | Asset-verified |
| AFA | 232 | taunt 07 - bang head on turnbuckle (12760) | Taunt 006 (identical) | Taunt 006 (15940) | exact |  | Asset-verified |
| AFA | 233 | taunt 04 - slash throat (9390) | Taunt 006 (identical) | Taunt 006 (11360) | exact |  | Asset-verified |
| AFA | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| AFA | 235 | taunt 126 - slash throat quick (9100) | Angle 01 (own anim on carrier) | Taunt 096 (10010) | exact |  | Asset-verified |
| SIKA | 227 | taunt 75 - slash throat - look out (8590) | Angle 01 (own anim on carrier) | Taunt 102 (10070) | exact |  | Asset-verified |
| SIKA | 228 | Big Show 01 - big guy whoa! (11770) | Taunt 018 (own anim on carrier) | Taunt 018 (15040) | exact |  | Asset-verified |
| SIKA | 229 | taunt 76 - Funkin crazy (8600) | Angle 01 (own anim on carrier) | Taunt 104 (10090) | exact |  | Asset-verified |
| SIKA | 230 | taunt 80 - slash throat - thumbs down (8640) | Angle 01 (own anim on carrier) | Taunt 115 (10200) | exact |  | Asset-verified |
| SIKA | 231 | Edge - slide - intense pose (12520) | Edge (identical) | Edge (15630) | exact |  | Asset-verified |
| SIKA | 232 | taunt 07 - bang head on turnbuckle (12760) | Taunt 006 (identical) | Taunt 006 (15940) | exact |  | Asset-verified |
| SIKA | 233 | taunt 04 - slash throat (9390) | Taunt 006 (identical) | Taunt 006 (11360) | exact |  | Asset-verified |
| SIKA | 234 | taunt 06 (12840) | Taunt 005 (own anim on carrier) | Taunt 005 (11480) | closest | 100 | Asset-verified |
| SIKA | 235 | taunt 128 - throat slash alt (9120) | Angle 01 (own anim on carrier) | Taunt 116 (10210) | exact |  | Asset-verified |
| ADRIAN ADONIS | 227 | Women 02 - blow kiss (12160) | Women 03 (own anim on carrier) | Women 03 (14860) | exact |  | Asset-verified |
| ADRIAN ADONIS | 228 | Meat 01 - look at my body (11960) | Taunt 007 (identical) | Taunt 007 (14930) | exact |  | Asset-verified |
| ADRIAN ADONIS | 229 | taunt 84 - Rude swivel (8680) | Angle 01 (own anim on carrier) | Taunt 076 (9810) | exact |  | Asset-verified |
| ADRIAN ADONIS | 230 | taunt 21 - Goldust (12400) | Taunt 012 (own anim on carrier) | Taunt 012 (14980) | exact |  | Asset-verified |
| ADRIAN ADONIS | 231 | taunt 10 - back off beg (12650) | Taunt 008 (own anim on carrier) | Taunt 008 (15780) | closest | 100 | Asset-verified |
| ADRIAN ADONIS | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| ADRIAN ADONIS | 233 | Val Venis - gyration (9350) | Venis (identical) | Venis (11300) | exact |  | Asset-verified |
| ADRIAN ADONIS | 234 | taunt 09 (12870) | HBK (own anim on carrier) | Taunt 012 (16010) | closest | 100 | Asset-verified |
| ADRIAN ADONIS | 235 | Chris Jericho - arms up - crowd hates me? (11820) | Taunt 040 (identical) | Taunt 040 (15260) | exact |  | Asset-verified |
| JUNK YARD DOG | 227 | taunt 60 - Dogface Gremlin (8440) | Angle 01 (own anim on carrier) | Taunt 167 (10720) | exact |  | Asset-verified |
| JUNK YARD DOG | 228 | taunt 34 - tense up (8180) | Angle 01 (own anim on carrier) | Taunt 113 (10180) | exact |  | Asset-verified |
| JUNK YARD DOG | 229 | The Rock - get up! (12100) | Angle 01 (own anim on carrier) | Taunt 179 (10840) | exact |  | Asset-verified |
| JUNK YARD DOG | 230 | taunt 99 (8830) | Angle 01 (own anim on carrier) | Taunt 075 (9800) | closest | 68 | Asset-verified |
| JUNK YARD DOG | 231 | taunt 19 - doggie! (9260) | Austin (own anim on carrier) | Taunt 020 (11200) | closest | 100 | Asset-verified |
| JUNK YARD DOG | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| JUNK YARD DOG | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| JUNK YARD DOG | 234 | taunt 12 (9470) | Taunt 004 (own anim on carrier) | Taunt 004 (11470) | closest | 100 | Asset-verified |
| JUNK YARD DOG | 235 | taunt 60 - Dogface Gremlin (8440) | Angle 01 (own anim on carrier) | Taunt 167 (10720) | exact |  | Asset-verified |
| DON MURACO | 227 | taunt 79 - beckon crowd (8630) | Angle 01 (own anim on carrier) | Taunt 110 (10150) | exact |  | Asset-verified |
| DON MURACO | 228 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| DON MURACO | 229 | taunt 39 - loosen waist (8230) | Angle 01 (own anim on carrier) | Taunt 069 (9740) | exact |  | Asset-verified |
| DON MURACO | 230 | taunt 110 - piledriver call (8940) | Angle 01 (own anim on carrier) | Taunt 123 (10280) | exact |  | Asset-verified |
| DON MURACO | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| DON MURACO | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| DON MURACO | 233 | taunt 01 - arms out (9360) | Taunt 003 (identical) | Taunt 003 (11330) | exact |  | Asset-verified |
| DON MURACO | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| DON MURACO | 235 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 227 | taunt 40 - loosen arm (8240) | Angle 01 (own anim on carrier) | Taunt 070 (9750) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 228 | taunt 33 - clap - it's over (8170) | Angle 01 (own anim on carrier) | Taunt 100 (10050) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 229 | taunt 61 - arms back to crowd (8450) | Angle 01 (own anim on carrier) | Taunt 168 (10730) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 230 | taunt 85 - lariat arm (8690) | Angle 01 (own anim on carrier) | Taunt 089 (9940) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 231 | taunt 03 - lariat call (12580) | Austin (own anim on carrier) | Taunt 010 (11100) | closest | 100 | Asset-verified |
| COWBOY BOB ORTON | 232 | taunt 02 - stretch on ropes (12710) | Austin (own anim on carrier) | Taunt 013 (11290) | closest | 100 | Asset-verified |
| COWBOY BOB ORTON | 233 | taunt 05 - fist up (9400) | Taunt 005 (identical) | Taunt 005 (11350) | exact |  | Asset-verified |
| COWBOY BOB ORTON | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| COWBOY BOB ORTON | 235 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| RON BASS | 227 | taunt 128 - throat slash alt (9120) | Angle 01 (own anim on carrier) | Taunt 116 (10210) | exact |  | Asset-verified |
| RON BASS | 228 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| RON BASS | 229 | taunt 82 - arm out - adjust trunks (8660) | Angle 01 (own anim on carrier) | Taunt 163 (10680) | exact |  | Asset-verified |
| RON BASS | 230 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| RON BASS | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| RON BASS | 232 | taunt 12 - casual lean (9330) | Austin (own anim on carrier) | Taunt 009 (11250) | exact |  | Asset-verified |
| RON BASS | 233 | taunt 06 - clap (9410) | Taunt 008 (identical) | Taunt 008 (11380) | exact |  | Asset-verified |
| RON BASS | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| RON BASS | 235 | taunt 119 - Hansen Texas horns (9030) | Angle 01 (own anim on carrier) | Taunt 090 (9950) | closest | 84 | Asset-verified |
| HARLEY RACE | 227 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |
| HARLEY RACE | 228 | taunt 49 - wrist check (8330) | Taunt 020 (identical) | Taunt 020 (15060) | exact |  | Asset-verified |
| HARLEY RACE | 229 | taunt 121 - come on - 2 hands (9050) | Angle 01 (own anim on carrier) | Taunt 091 (9960) | exact |  | Asset-verified |
| HARLEY RACE | 230 | taunt 62 - it's over - normal (8460) | Taunt 016 (own anim on carrier) | Taunt 016 (15020) | exact |  | Asset-verified |
| HARLEY RACE | 231 | taunt 11 - clear head (9180) | Austin (own anim on carrier) | Taunt 009 (11090) | closest | 100 | Asset-verified |
| HARLEY RACE | 232 | taunt 09 - pump fist once (9300) | Austin (own anim on carrier) | Taunt 007 (11230) | exact |  | Asset-verified |
| HARLEY RACE | 233 | taunt 08 - beckon crowd (9430) | Taunt 002 (identical) | Taunt 002 (11320) | exact |  | Asset-verified |
| HARLEY RACE | 234 | taunt 10 (9450) | Taunt 001 (own anim on carrier) | Taunt 001 (11440) | closest | 100 | Asset-verified |
| HARLEY RACE | 235 | taunt 70 - arm up - look at bicep (8540) | Angle 01 (own anim on carrier) | Taunt 181 (10860) | exact |  | Asset-verified |

Empty slots (no source taunt): 32. Runtime: Awaiting physical Windows gameplay validation.

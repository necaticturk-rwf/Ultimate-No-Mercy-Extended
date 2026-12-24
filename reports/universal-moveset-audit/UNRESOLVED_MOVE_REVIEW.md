# Unresolved move review (Phase 1, 2026-12-24)

**Status: Source verified. Nothing has been changed.** Rows are Tier E. Phase 2 proposes candidates. Low-confidence candidates
wait for the user's approval.

## 1. Structural: no equivalent slot in No Mercy (not move errors)

| Source | Rows | Source slots |
| --- | ---: | --- |
| Saturday Night | 454 | 166, 167, 169, 170, 171, 282, 283; 102 (whip special) where it cannot be placed |
| ECW House Party | 500 | same |
| Hulkamania 64 Beta 2 | 598 | same |

No Mercy's moveset layout has no slot for these WrestleMania 2000-family entries. The 102 whip special is placed in slots
94/95 where a verified pair exists. No action unless a later study finds a slot.

## 2. Hulkamania "Arm dragon screw": the continuation child (28 derived slots)

Wrestlers (derived slot):
- Ultimate Warrior 6; Roddy Piper 6; Brutus Beefcake 21; Jake Roberts 21; Ricky Steamboat 26, 288; Big Bossman 11;
- Randy Savage 21; Rick Rude 21; Honky Tonk Man 6; Mr. Perfect 11; Virgil 21; Bret Hart 21; Crush 6; Haku 6;
- Paul Roma 11; Hercules 21; Shawn Michaels 11; Marty Jannetty 36; Warlord 21; Razor Ramon 21; Zeus 21; Mr. Fuji 6;
- Tito Santana 288; Bad News Brown 6; Paul Orndorff 11; Jim Brunzell 41; Junk Yard Dog 6.

What happens now:
- The parent move 340 is mapped: 25 times exact to No Mercy's "Arm Dragon Screw" (16220), and 3 times as an own animation on
  "Belly to Back Flip Suplex".
- Its derived child 342 has source record type 80, which No Mercy's 16222 does not have, so the converter reports
  `derived_variant_needs_a_compatible_record` for the child.

Candidate:
- Saturday Night's verified signature fix (`arm_dragon_screw`) keeps the child on No Mercy's native record type, where the
  animation, role and missing next step agree (342 → 16222).
- Today that fix is limited to one Saturday Night record. Phase 2 generalises it to every record whose files and non-slot
  flags pass the same check.
- Expected class: A for the child. Not claimed until Phase 2 runs.

## 3. Hulkamania taunt and entrance slots left empty (68)

The source taunts are Hulkamania's own additions: move IDs 13080–13790, mostly unnamed. They have no No Mercy taunt with a
compatible record and end pose, so the slot is empty (installed value 0).

| Wrestler | Slots: source move |
| --- | --- |
| The Ultimate Warrior | 211, 212, 215, 216 (ground attacks): 13790, 225: 13100, 235: 13550 |
| Road Warrior Hawk | 225: 13200, 230: 13350, 235: 13350 |
| Hacksaw Jim Duggan | 225: 13080, 230: 13410 |
| Brutus Beefcake | 225: 13110, 227: 13340, 230: 13330 |
| Jake The Snake Roberts | 225: 13120 |
| Ricky Steamboat | 225: 13780 |
| Hulk Hogan | 225: 13090, 228: 13360 |
| Big Bossman | 225: 13750 |
| Randy Savage | 225: 13280 |
| Rick Rude | 226: 13480, 230: 13480 |
| Honky Tonk Man | 225: 13180 |
| Mr. Perfect | 225: 13170, 244: 10080 |
| Koko B. Ware | 225: 13150, 227: 13440, 230: 13450, 235: 13450 |
| Sgt. Slaughter | 226: 13710, 229: 13720, 230: 13710 |
| The Iron Sheik | 224: 13390, 226: 13400, 227: 13390, 230: 13400 |
| Jim Neidhart | 226: 13460, 227: 13460 |
| Sid Justice | 227: 13700 |
| Andre the Giant | 225: 13140 |
| Ric Flair | 225: 13130, 236: Bow pin |
| Undertaker | 225: Undertaker |
| Kamala | 227: 13420 |
| Papa Shango | 226: 13690, 230: 13690 |
| Earthquake | 225: 13760, 226: 13580, 230: 13580, 235: 13580 |
| Texas Tornado | 226: 13670, 227: 13660, 230: 13670 |
| Ted DiBiase | 224: 13540, 225: 13290, 227: 13540 |
| Dusty Rhodes | 225: 13230 |
| Bam Bam Bigelow | 225: 13770 |
| Jimmy Snuka | 224: 13530, 225: 13270, 227: 13530, 228: 13520, 235: 13520 |
| Nikolai Volkoff | 224: 13680, 226: 13680, 227: 13680 |
| Hillbilly Jim | 224: 13620, 225: 13260, 226: 13630, 227: 13620, 228: 13640, 230: 13630, 235: 13630 |
| Junk Yard Dog | 225: 13260 |

Phase 2 proposal:
- rank every No Mercy taunt of the slot's kind by `taunt_motion_similarity`, relaxing only the record-type check (never
  the end-pose kind);
- character-appropriate picks only among equally close candidates;
- show each candidate in the repair preview as **"Gözden geçirme gerekli"** with its score. Nothing is applied without
  approval.

## 4. ECW (1)

HOS, slot 253 (submission variant), source move 10170: no compatible source motion. No Mercy slot 253 accepts only
"Triangle Hold". The candidate is reviewed in Phase 2.

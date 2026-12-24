# Hulkamania 64 Beta 2 — wrestler appearance audit

Date: 2026-12-22. Branch `claude/nice-galileo-hjfu67`. Scope: every wrestler the importer supports (79 of 82 named; Road Warrior Animal, Brian Blair and Sherri stay unsupported) and all four attires of each: **316 attires**.

## Method

- **Source (Hulkamania ROM):** each attire is loaded the way the hack loads it: its select packer, its unpacker and its match loader (0x800144C0), run in the importer's MIPS interpreter on the rebuilt Expansion Pak image. The face (part 20) and the 19 body parts are captured with their meshes, textures and palettes.
- **Intermediate:** the captured palettes of every part, old build (flag 0x8004A050 clear, as the 0e96970 prerelease) and new build, compared part by part (`DUMP_PAL` debug capture in cloud staging; not committed: extracted data).
- **Final:** the converted No Mercy wrestler folders (model files, `photo*.bin` portraits) of both builds, compared file by file; portraits rendered to a montage and inspected for Junkyard Dog, Tony Atlas, Rocky Johnson and Adrian Adonis.
- Skin tone set: the face palette identifies which of the source game's five skin ramps an attire uses (mean luminance of the ramp's first eight colours: 167.5 light, 166.8 light-warm, 128.9 tanned, 109.0 dark, 159.6 pale).

## Summary

| Item | Count |
| --- | --- |
| Wrestlers audited | 79 |
| Attires audited | 316 |
| Attires whose converted model changed (palettes and/or meshes) | 231 |
| Attires whose skin tone set changed | 231 |
| Attires with a mesh correction (hands/forearm parts 9, 10, 17, 18) | 10 |
| Wrestlers whose new skin set differs between attires | 0 |
| Wrestlers whose old skin set differed between attires | 16 |
| Missing or invalid body-part references (new) | 0 (all 79 pass the importer's 20-part / face / scale / file-reference checks) |

Every attire of every wrestler now uses one skin set for face, neck, torso, arms, hands and legs: the parts whose palette follows the skin field changed together (in 204 attires parts 2–7, 9–14 and 16–20; in the rest a subset or superset, depending on which body parts the attire leaves bare). Costume colours are part of the same source palette files the hack selects for a skin set; nothing was recoloured by the importer.

## Mandatory wrestlers

| Wrestler | Attire | Old skin set | New skin set | Result |
| --- | --- | --- | --- | --- |
| JUNK YARD DOG | 1 | 0 light | 3 dark | corrected |
| JUNK YARD DOG | 2 | 0 light | 3 dark | corrected |
| JUNK YARD DOG | 3 | 0 light | 3 dark | corrected |
| JUNK YARD DOG | 4 | 0 light | 3 dark | corrected |
| MR.USA TONY ATLAS | 1 | 0 light | 3 dark | corrected |
| MR.USA TONY ATLAS | 2 | 0 light | 3 dark | corrected |
| MR.USA TONY ATLAS | 3 | 0 light | 3 dark | corrected |
| MR.USA TONY ATLAS | 4 | 0 light | 3 dark | corrected |
| ROCKY JOHNSON | 1 | 0 light | 3 dark | corrected |
| ROCKY JOHNSON | 2 | 0 light | 3 dark | corrected |
| ROCKY JOHNSON | 3 | 0 light | 3 dark | corrected |
| ROCKY JOHNSON | 4 | 0 light | 3 dark | corrected |
| ADRIAN ADONIS | 1 | 2 tanned | 0 light | corrected |
| ADRIAN ADONIS | 2 | 2 tanned | 0 light | corrected |
| ADRIAN ADONIS | 3 | 2 tanned | 0 light | corrected |
| ADRIAN ADONIS | 4 | 0 light | 0 light | unchanged (already right) |

- **Junkyard Dog, Tony Atlas, Rocky Johnson:** all four attires were converted with the lightest skin set (0) because the skin field was decoded wrongly. They now use the source's dark set (3) on face and body; the portraits show dark skin and dark hair. Muscular proportions (source scale) and costumes are unchanged.
- **Adrian Adonis:** attires 1–3 got the tanned set (2) and attire 4 the light set (0): the user's "darker in three attires, lighter in the fourth" was the decoding fault, not the source. The source uses the light set in all four. His hair is **authentically different**: attires 1–3 are blond, attire 4 has black hair (portrait check). That difference is kept.

## Every wrestler

Skin set per attire, old → new (digits = attires 1–4). "Mesh" marks attires whose hand/forearm meshes were also corrected.

| Slot | ID | Wrestler | Old | New | Attires changed | Mesh | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | `hulkamania64_beta2_0001` | THE ULTIMATE WARRIOR | 4440 | 2222 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 2 | `hulkamania64_beta2_0002` | HULK HOGAN | 3332 | 2222 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 3 | `hulkamania64_beta2_0003` | SGT. SLAUGHTER | 1001 | 0000 | 2/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 4 | `hulkamania64_beta2_0004` | SID JUSTICE | 3333 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 5 | `hulkamania64_beta2_0005` | RIC FLAIR | 3333 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 6 | `hulkamania64_beta2_0101` | UNDERTAKER | 2113 | 4444 | 4/4 | 2 | Asset-verified; awaiting physical Windows gameplay validation |
| 7 | `hulkamania64_beta2_0102` | EARTHQUAKE | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 8 | `hulkamania64_beta2_0103` | TED DIBIASE | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 9 | `hulkamania64_beta2_0104` | IRWIN R. SCHYSTER | 0001 | 0000 | 1/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 10 | `hulkamania64_beta2_0105` | ROAD WARRIOR HAWK | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 12 | `hulkamania64_beta2_0107` | ROWDY RODDY PIPER | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 13 | `hulkamania64_beta2_0108` | BRIAN KNOBBS | 3333 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 14 | `hulkamania64_beta2_0109` | JERRY SAGGS | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 15 | `hulkamania64_beta2_010b` | JIMMY HART | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 16 | `hulkamania64_beta2_0201` | HACKSAW JIM DUGGAN | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 17 | `hulkamania64_beta2_0202` | BRUTUS BEEFCAKE | 4114 | 1111 | 2/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 18 | `hulkamania64_beta2_0203` | JAKE THE SNAKE ROBERTS | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 19 | `hulkamania64_beta2_0204` | RICKY THE DRAGON STEAMBOAT | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 20 | `hulkamania64_beta2_0301` | BIG BOSSMAN | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 21 | `hulkamania64_beta2_0302` | AKEEM | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 22 | `hulkamania64_beta2_0303` | TYPHOON | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 23 | `hulkamania64_beta2_0304` | MACHO MAN RANDY SAVAGE | 4444 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 24 | `hulkamania64_beta2_0401` | RAVISHING RICK RUDE | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 25 | `hulkamania64_beta2_0402` | HONKY TONK MAN | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 26 | `hulkamania64_beta2_0403` | MR. PERFECT | 3333 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 27 | `hulkamania64_beta2_0404` | TULLY BLANCHARD | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 28 | `hulkamania64_beta2_0405` | ARN ANDERSON | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 29 | `hulkamania64_beta2_0406` | KOKO B. WARE | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 30 | `hulkamania64_beta2_0502` | THE IRON SHEIK | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 31 | `hulkamania64_beta2_0503` | BUSHWHACKER LUKE | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 32 | `hulkamania64_beta2_0504` | BUSHWHACKER BUTCH | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 33 | `hulkamania64_beta2_0505` | VIRGIL | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 34 | `hulkamania64_beta2_0506` | JIM NEIDHART | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 35 | `hulkamania64_beta2_0507` | BRET HART | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 36 | `hulkamania64_beta2_0601` | CRUSH | 1110 | 0000 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 37 | `hulkamania64_beta2_0602` | AX | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 38 | `hulkamania64_beta2_0603` | SMASH | 1110 | 0000 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 39 | `hulkamania64_beta2_0701` | HAKU | 0000 | 2222 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 40 | `hulkamania64_beta2_0702` | DAVEY BOY SMITH | 0011 | 1111 | 2/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 41 | `hulkamania64_beta2_0704` | ANDRE THE GIANT | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 42 | `hulkamania64_beta2_0801` | PAUL ROMA | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 43 | `hulkamania64_beta2_0802` | HERCULES | 1111 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 44 | `hulkamania64_beta2_0803` | SHAWN MICHAELS | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 45 | `hulkamania64_beta2_0804` | MARTY JANETTY | 4444 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 46 | `hulkamania64_beta2_0901` | BARBARIAN | 2222 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 47 | `hulkamania64_beta2_0902` | WARLORD | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 48 | `hulkamania64_beta2_0903` | RAZOR RAMON | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 49 | `hulkamania64_beta2_0904` | RICK STEINER | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 50 | `hulkamania64_beta2_0905` | SCOTT STEINER | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 67 | `hulkamania64_beta2_0a01` | ZEUS | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 68 | `hulkamania64_beta2_0a02` | KAMALA | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 69 | `hulkamania64_beta2_0a03` | PAPA SHANGO | 2222 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 70 | `hulkamania64_beta2_0a04` | MR. FUJI | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 71 | `hulkamania64_beta2_0a05` | THE MOUNTIE | 1012 | 0000 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 72 | `hulkamania64_beta2_0a06` | BOBBY HEENAN | 2222 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 73 | `hulkamania64_beta2_0a07` | GREG VALENTINE | 2222 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 76 | `hulkamania64_beta2_0d01` | OWEN HART | 3333 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 77 | `hulkamania64_beta2_0d02` | TEXAS TORNADO | 0000 | 1111 | 4/4 | 4 | Asset-verified; awaiting physical Windows gameplay validation |
| 78 | `hulkamania64_beta2_0d03` | TITO SANTANA | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 79 | `hulkamania64_beta2_0d04` | RICK MARTEL | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 80 | `hulkamania64_beta2_0d05` | BAD NEWS BROWN | 4444 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 81 | `hulkamania64_beta2_0d06` | DUSTY RHODES | 3344 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 82 | `hulkamania64_beta2_0d07` | DINO BRAVO | 2200 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 83 | `hulkamania64_beta2_0d08` | BAM BAM BIGELOW | 0044 | 0000 | 2/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 84 | `hulkamania64_beta2_0d09` | PAUL ORNDORFF | 0000 | 1111 | 4/4 | 4 | Asset-verified; awaiting physical Windows gameplay validation |
| 85 | `hulkamania64_beta2_0d0a` | JIMMY SNUKA | 0200 | 2222 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 86 | `hulkamania64_beta2_0d0b` | NIKOLAI VOLKOV | 0000 | 0000 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 87 | `hulkamania64_beta2_0d0c` | JIM BRUNZELL | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 89 | `hulkamania64_beta2_0d0e` | MR.USA TONY ATLAS | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 90 | `hulkamania64_beta2_0d0f` | ROCKY JOHNSON | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 91 | `hulkamania64_beta2_0d10` | HILLBILLY JIM | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 92 | `hulkamania64_beta2_0d11` | AFA | 2222 | 2222 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 93 | `hulkamania64_beta2_0d12` | SIKA | 2222 | 2222 | 0/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 94 | `hulkamania64_beta2_0d13` | ADRIAN ADONIS | 2220 | 0000 | 3/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 95 | `hulkamania64_beta2_0d14` | JUNK YARD DOG | 0000 | 3333 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 96 | `hulkamania64_beta2_0d15` | DON MURACO | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 97 | `hulkamania64_beta2_0d16` | COWBOY BOB ORTON | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 98 | `hulkamania64_beta2_0d17` | RON BASS | 0000 | 1111 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |
| 99 | `hulkamania64_beta2_0d18` | HARLEY RACE | 2221 | 0000 | 4/4 |  | Asset-verified; awaiting physical Windows gameplay validation |

## Not covered

- In-game rendering (lighting, vertex colour modulation by the No Mercy renderer) is not tested here: Awaiting physical Windows gameplay validation.
- Hair colour is checked from portraits for the four mandatory wrestlers; for the rest, hair/face fields are decoded by the same corrected path (fields s[0x0A], s[0x1B], s[0x27]) and are Asset-verified only.
- Entrance music is not converted (out of scope).

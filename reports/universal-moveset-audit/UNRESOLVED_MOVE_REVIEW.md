# Unresolved move review (Phase 1, 2026-12-24)

**Status:** Phase 1 baseline, Source verified; Phase 2 results below (Implemented, commit b779b19, off by default). Nothing has been changed in any installation. Rows are Tier E. Phase 2 proposes candidates. Low-confidence candidates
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

## Phase 2 status (2026-12-24)

| Item | Phase 1 | After Phase 2 | Status |
| --- | ---: | ---: | --- |
| Structural rows (no No Mercy slot) | 454 / 500 / 598 | unchanged | By design |
| Hulkamania Arm Dragon Screw child (342) | 28 | **3** | 25 resolved by the verified native child rule (342 → 16222, now for every source). The 3 left (Ricky Steamboat 26, Marty Jannetty 36, Jim Brunzell 41) have a parent on a source animation, so no native child exists. |
| Hulkamania empty taunt/entrance slots | 68 (Phase 1 count, 79 records) | 71 rows (81 records) | 70 have **no source animation** in the ROM's animation table (`source_animation_available: false`), so there is no source evidence to match and they stay empty. 1 (Undertaker 225) has review candidates: GENERIC 01 (76), Women (67). Not applied. |
| ECW HOS slot 253 | 1 | 1 | Unchanged; no compatible source motion. |
| ECW taunts whose closest native is below 75 | — | **15** | Source animation kept, on the closest carrier. Listed below; user decision. |
| Finisher-marked carriers of low confidence | — | 70 / 32 / 85 | Kept unless something better exists; listed below. |
| Carriers with a submission bit different from the source's | 61 / 54 / 82 | **12 / 14 / 21** | No compatible carrier with the same bit; listed below. |

### ECW taunts kept as source animations (closest native taunt below 75)

| Wrestler | Slots | Source taunt | Carrier now | Closest native (score) |
| --- | --- | --- | --- | --- |
| Raven | 227, 228, 229 | Arms Up | Angle 01 | Taunt 129 (73) |
| Raven | 232 | taunt 08 - Raven slouch | Austin | Taunt 011 (74) |
| Lance Storm | 230, 235 | Arms Up | Angle 01 | Taunt 129 (73) |
| Axl Rotten | 227, 228, 229 | Arms Up | Angle 01 | Taunt 129 (73) |
| "Flyboy" Rocco Rock | 230 | House Party | Dude 02 | Taunt 010 (67) |
| Johnny Grunge | 227, 228, 229, 235 | House Party | Dude 02 | Taunt 010 (67) |
| Dudley Dudley | 232 | taunt 08 - Raven slouch | Austin | Taunt 011 (74) |

Choices for the user (Phase 3 preview):
- keep the source animation (default);
- or accept the closest native taunt.

### Finisher-marked slots whose carrier is of low confidence (after Phase 2)

Format: wrestler slot: source move on carrier (carrier motion similarity). The source animation plays when own animations run.

**Saturday Night (70):** STING 240: Sharpshooter on Ankle Lock (0); HARLEY RACE 30: Piledriver 01 on Front Face Pancake (0); HARLEY RACE 40: Double underhook suplex on Tiger Driver (40); HARLEY RACE 70: Fisherman suplex on Orange Crush Pin (65); HARLEY RACE 81: Sleeper hold on Tazzmission (66); HARLEY RACE 202: Running knee lift on Chyna Handspring Elbow (29); T.FUJINAMI 50: Shoulder thrusts on Bearhug (28); T.FUJINAMI 128: Super dragon screw on Diamond Dust (29); DUSTY RHODES 50: Swinging neckbreaker on Belly to Back Flip Suplex (31); DUSTY RHODES 81: Sleeper hold on Tazzmission (66); MIKE ROTUNDA 70: Double underhook suplex on Brainbuster DDT (30); DR. DEATH 81: Neck drop on Burning Hammer (0); DR. DEATH 200: Running body avalanche on Chyna Handspring Elbow (0); RON SIMMONS 70: Powerslam on Brainbuster DDT (28); BUTCH REED 60: Jumping piledriver on Front Face Pancake (0); BUTCH REED 70: Body press drop on Brainbuster DDT (0); NIKITA KOLOFF 81: Big clothesline on Burning Hammer (0); PAUL ORNDORFF 202: Running clothesline 01 on Chyna Handspring Elbow (28); DAN SPIVEY 81: Bulldog on Burning Hammer (29); LARRY ZBYSZCO 70: Guillotine choke with scissors on Big Swing (56); LARRY ZBYSZCO 81: Rear naked choke with scissors on Spinning Torture Rack (60); DUSTIN RHODES 81: Bulldog on Burning Hammer (29); STEVEN REGAL 25: Double underhook suplex on Tiger Driver (40); RICK RUDE 30: Shoulder thrusts on Bearhug (28); RICK RUDE 60: Jumping piledriver on Front Face Pancake (0); RICK RUDE 70: @ORude Awakening on Brainbuster DDT (29); ARN ANDERSON 40: Swinging neckbreaker on Belly to Back Flip Suplex (31); ARN ANDERSON 55: Jawbreaker on Belly to Back Flip Suplex (0); ARN ANDERSON 79: @OChop Block on Back Side Slam (28); BARRY WINDHAM 55: Stall suplex on Falcon Arrow (66); BARRY WINDHAM 77: Sideslam on Back Side Slam (31); BARRY WINDHAM 128: Superplex on Misty Frankensteiner (35); VADER 200: Running body avalanche on Chyna Handspring Elbow (0); VADER 204: Running body avalanche on Chyna Handspring Elbow (0); VADER 205: Body avalanche on Austin Punch (64); BOOKER T 71: Strong sambo suplex on  (0); STEVIE RAY 70: @OSlapjack on Brainbuster DDT (62); MARCUS BAGWELL 70: Fisherman suplex on Orange Crush Pin (65); RICK STEINER 118: Super belly to belly suplex on Cradle DDT (35); GREAT MUTA 74: Face crusher on Atomic Drop (0); FLYIN' BRIAN 30: Swinging neckbreaker on Belly to Back Flip Suplex (31); ABDULLAH THE BUTCHER 70: Choke takedown on Big Swing (60); ABDULLAH THE BUTCHER 79: Multiple headbutts on Back Side Slam (0); ANIMAL 70: Powerslam on Brainbuster DDT (28); MICHAEL HAYES 79: Back breaker on Back Side Slam (28); MICHAEL HAYES 81: Bulldog on Burning Hammer (29); TERRY GORDY 202: Running clothesline 04 on Chyna Handspring Elbow (0); JIMMY GARVIN 79: Back breaker on Back Side Slam (28); JIMMY GARVIN 81: Bulldog on Burning Hammer (29); TERRY FUNK 240: Spinning toe hold on Ankle Lock (0); JOHNNY B.BADD 262: Shooting star press on Body Splash (68); BOBBY EATON 35: @ODivorce Court on DDT 01 (34); BOBBY EATON 79: Back breaker on Back Side Slam (28); ROBERT GIBSON 55: Falling suplex on Brainbuster (41); ROBERT GIBSON 77: Bulldog on Back Side Slam (31); KEVIN SULLIVAN 35: Shoulder breaker on Body Press Drop (32); KEVIN SULLIVAN 40: Gordbuster 02 on Belly to Back Flip Suplex (31); KEVIN SULLIVAN 55: Jumping piledriver on Front Face Pancake (0); KEVIN SULLIVAN 79: Multiple headbutts on Back Side Slam (0); KEVIN SULLIVAN 204: Kitchen sink on Chyna Handspring Elbow (28); CACTUS JACK 79: Back rake on Back Side Slam (0); CACTUS JACK 80: Back rake on Back Side Slam (0); BUDDY LANDEL 55: Stall suplex on Falcon Arrow (66); THE ASSASSIN 79: Multiple headbutts on Back Side Slam (0); THE ASSASSIN 81: Chicken wing Headlock on Tazzmission (63); C.PARKER 60: Jumping piledriver on Front Face Pancake (0); C.PARKER 81: Abdominal stretch on Multiple German Suplex (0); PAUL ELLERING 55: Jumping piledriver on Front Face Pancake (0); PAUL ELLERING 60: Rib breaker on Body Press Drop (0); PAUL ELLERING 70: Front powerslam on Brainbuster DDT (56)

**ECW House Party (32):** "Franchise" Shane Douglas 70: Belly to back flip suplex on Brainbuster DDT (0); "Franchise" Shane Douglas 71: Fisherman DDT on  (0); Sandman 118: @OStomping on Hard Knee Strikes (29); Terry Funk 240: Spinning toe hold on Ankle Lock (0); Sandman '93 118: @OStomping on Hard Knee Strikes (29); Tazmaniac '93 123: Super belly to belly suplex on Cradle DDT (35); Steve Corino 70: Fisherman suplex on Orange Crush Pin (65); Steve Corino 81: @OOld School Expulsion on Burning Hammer (30); Stevie Richards 79: Sideslam on Back Side Slam (31); Jerry Lynn 81: Sleeper hold on Tazzmission (66); Tommy Dreamer 60: @OSuper Piledriver on Body Press Drop (0); Yoshihiro Tajiri 190: @OB@Ou@Oz@Oz@Os@Oa@Ow @OK@Oi@Oc@Ok on Axe Kick 01 (30); Mikey Whipwreck 77: School boy on German Suplex Pin (65); Mustafa 25: Drop suplex 02 on Brainbuster (0); Mustafa 70: @OBulldog Powerslam on Brainbuster DDT (0); Rob Van Dam 118: @ORVD Shoulder on Hard Knee Strikes (31); Tony Mamaluke 81: Reverse armbar on Tazzmission (55); The Blue Meanie 60: Falling powerslam on Body Press Drop (0); Super Nova 70: @OKryptonite Krunch on Brainbuster DDT (31); Spike Dudley 79: Face crusher on Back Side Slam (31); Taz 81: @OTazmission on Spinning Torture Rack (54); Taz 123: Super belly to belly suplex on Cradle DDT (35); Perry Saturn 238: Double ring stretch on Camel Clutch (69); Spanish Angel 60: Double underhook suplex on Tiger Driver (40); J.T. Smith 77: School boy on German Suplex Pin (65); Beulah McGillicutty 60: @OSuper Piledriver on Body Press Drop (0); Jazz 236: Tequila Sunrise on Armbar 01 (60); Mikey Whipwreck '00 77: School boy on German Suplex Pin (65); Chris Hamrick 60: @OSuper Piledriver on Body Press Drop (0); Julio Dinero 40: STO on Body Press Drop (0); Dean Malenko 30: Double underhook suplex on Tiger Driver (40); Dean Malenko 240: Texas cloverleaf on Ankle Lock (60)

**Hulkamania 64 Beta 2 (85):** HULK HOGAN 35: Rib breaker on Body Press Drop (0); HULK HOGAN 211: @ORunning Legdrop on Leg Drop (50); HULK HOGAN 236: @OHulk Leg Drop on Face Stretch (0); SGT. SLAUGHTER 128: Superplex on Misty Frankensteiner (35); RIC FLAIR 30: Double underhook suplex on Tiger Driver (40); RIC FLAIR 128: Big chop on Diamond Dust (0); UNDERTAKER 128: Undertaker walk on the rope on Diamond Dust (0); UNDERTAKER 236: Darkness pin on Armbar 01 (68); EARTHQUAKE 70: Earthquake Splash on Jack Hammer (64); EARTHQUAKE 211: @ORunning Earthquake on Hip Press (50); TED DIBIASE 35: Double underhook suplex on Tiger Driver (40); TED DIBIASE 60: Piledriver 01 on Front Face Pancake (0); ROAD WARRIOR HAWK 70: Falling neckbreaker on Brainbuster DDT (29); ROAD WARRIOR HAWK 72: Falling neckbreaker on Brainbuster DDT (29); hulkamania64_beta2_0106 72: @OBulldog Powerslam on Brainbuster DDT (0); ROWDY RODDY PIPER 79: Bulldog on Back Side Slam (31); ROWDY RODDY PIPER 81: Sleeper hold on Tazzmission (66); HACKSAW JIM DUGGAN 60: Rib breaker on Body Press Drop (0); BRUTUS BEEFCAKE 77: Back drop on Back Side Slam (0); BIG BOSSMAN 202: Running body avalanche on Chyna Handspring Elbow (0); AKEEM 70: @OBearhug on Big Swing (0); AKEEM 81: Multiple headbutts on Burning Hammer (0); AKEEM 151: Suplex to outside on Chokeslam to Outside (30); TYPHOON 60: Falling powerslam on Body Press Drop (0); TYPHOON 202: Running body avalanche on Chyna Handspring Elbow (0); MACHO MAN RANDY SAVAGE 35: Rib breaker on Body Press Drop (0); RAVISHING RICK RUDE 60: @OSuper Piledriver on Body Press Drop (0); MR. PERFECT 118: Big chop on Hard Knee Strikes (29); MR. PERFECT 128: Cradle DDT on Misty Frankensteiner (33); ARN ANDERSON 40: Swinging neckbreaker on Belly to Back Flip Suplex (31); ARN ANDERSON 55: Jawbreaker on Belly to Back Flip Suplex (0); ARN ANDERSON 79: @OChopBlock on Back Side Slam (29); KOKO B. WARE 70: Stalling brainbuster on Big Swing (63); KOKO B. WARE 79: Bulldog on Back Side Slam (31); THE IRON SHEIK 81: Abdominal neck wrench on Tazzmission (56); VIRGIL 77: School boy on German Suplex Pin (65); JIM NEIDHART 70: Front powerslam on Brainbuster DDT (56); BRET HART 60: Jumping piledriver on Front Face Pancake (0); BRET HART 78: Pendulum back breaker on Back Side Slam (0); BRET HART 240: Sharpshooter on Ankle Lock (0); CRUSH 40: Jumping piledriver on Front Face Pancake (0); CRUSH 128: Superplex on Misty Frankensteiner (35); AX 81: Big clothesline on Burning Hammer (0); SMASH 40: Shoulder breaker on Body Press Drop (32); HAKU 20: Giant headbutt on Arm Dragon Screw (0); HAKU 45: Shoulder breaker on Body Press Drop (32); HAKU 60: Piledriver 01 on Front Face Pancake (0); HAKU 123: @OStomping on Hard Knee Strikes (29); DAVEY BOY SMITH 40: Jumping piledriver on Front Face Pancake (0); DAVEY BOY SMITH 55: Stall suplex on Falcon Arrow (66); DAVEY BOY SMITH 70: @OBulldog Powerslam on Brainbuster DDT (0); PAUL ROMA 70: Double underhook suplex on Brainbuster DDT (30); PAUL ROMA 79: Sideslam on Back Side Slam (31); PAUL ROMA 81: Pendulum back breaker on Burning Hammer (0); HERCULES 35: Front powerslam on Body Press Drop (0); HERCULES 79: Pendulum back breaker on Back Side Slam (0); SHAWN MICHAELS 30: Swinging neckbreaker on Belly to Back Flip Suplex (31); WARLORD 55: Stall suplex on Falcon Arrow (66); WARLORD 70: @OBulldog Powerslam on Brainbuster DDT (0); WARLORD 78: Sideslam on Back Side Slam (31); WARLORD 81: @OFull Nelson on Multiple German Suplex (64); RICK STEINER 81: Bulldog on Burning Hammer (29); RICK STEINER 128: @O Steiner Bulldog on Diamond Dust (0); ZEUS 55: Stall suplex on Falcon Arrow (66); ZEUS 70: @OBulldog Powerslam on Brainbuster DDT (0); ZEUS 78: Sideslam on Back Side Slam (31); ZEUS 81: @OFull Nelson on Multiple German Suplex (64); KAMALA 79: Multiple headbutts on Back Side Slam (0); KAMALA 200: Running body avalanche on Chyna Handspring Elbow (0); THE MOUNTIE 35: Double underhook suplex on Tiger Driver (40); THE MOUNTIE 81: Abdominal stretch on Multiple German Suplex (0); OWEN HART 79: Jumping heel kick on Back Side Slam (0); OWEN HART 240: Sharpshooter on Ankle Lock (0); TEXAS TORNADO 79: Bulldog on Back Side Slam (31); PAUL ORNDORFF 81: @OFull Nelson on Multiple German Suplex (64); PAUL ORNDORFF 202: Running clothesline 01 on Chyna Handspring Elbow (28); JIMMY SNUKA 70: Snuka Chop on Brainbuster DDT (29); hulkamania64_beta2_0d0d 83: Sleeper hold on Tazzmission (66); JUNK YARD DOG 70: JYD Headbutts on Big Swing (57); JUNK YARD DOG 81: Multiple headbutts on Burning Hammer (0); HARLEY RACE 30: Piledriver 01 on Front Face Pancake (0); HARLEY RACE 40: Double underhook suplex on Tiger Driver (40); HARLEY RACE 70: @O Perfect Plex on Orange Crush Pin (33); HARLEY RACE 81: Sleeper hold on Tazzmission (66); HARLEY RACE 202: Running knee lift on Chyna Handspring Elbow (29)


### Carriers whose submission bit still differs from the source move (no compatible carrier with the same bit)

**Saturday Night (12):** STING 287: Powerbomb pin on Chop Down; RIC FLAIR 55: Stall suplex on Falcon Arrow; BARRY WINDHAM 55: Stall suplex on Falcon Arrow; MARCUS BAGWELL 240: Figure 4 pin on Reverse Figure 4 Leg Lock; STAN HANSEN 55: Stall suplex on Falcon Arrow; FLYIN' BRIAN 55: Stall suplex on Falcon Arrow; ABDULLAH THE BUTCHER 35: Stall suplex on Falcon Arrow; ANIMAL 35: Stall suplex on Falcon Arrow; TERRY FUNK 35: Stall suplex on Falcon Arrow; BUDDY LANDEL 55: Stall suplex on Falcon Arrow; THE ASSASSIN 55: Stall suplex on Falcon Arrow; C.PARKER 55: Stall suplex on Falcon Arrow

**ECW House Party (14):** "Franchise" Shane Douglas 55: Stall suplex on Falcon Arrow; Terry Funk 35: Stall suplex on Falcon Arrow; Steve Corino 55: Stall suplex on Falcon Arrow; Masato Tanaka 55: Stall suplex on Falcon Arrow; Jerry Lynn 35: Stall suplex on Falcon Arrow; D-Von Dudley 55: Stall suplex on Falcon Arrow; Dudley Dudley 45: Stall suplex on Falcon Arrow; HOS 45: Stall suplex on Falcon Arrow; HOS 50: Stall suplex on Falcon Arrow; HOS 55: Stall suplex on Falcon Arrow; HOS 60: Stall suplex on Falcon Arrow; Francine 55: Stall suplex on Falcon Arrow; Al Snow 55: Stall suplex on Falcon Arrow; Brian Lee 35: Stall suplex on Falcon Arrow

**Hulkamania 64 Beta 2 (21):** THE ULTIMATE WARRIOR 287: Snake eyes on Chop Down; UNDERTAKER 236: Darkness pin on Armbar 01; ROAD WARRIOR HAWK 55: Stall suplex on Falcon Arrow; HACKSAW JIM DUGGAN 287: Running knee strike on Knee Strikes 01; BRUTUS BEEFCAKE 55: Stall suplex on Falcon Arrow; RICKY THE DRAGON STEAMBOAT 5: Small package on Chop Down; JIM NEIDHART 55: Stall suplex on Falcon Arrow; DAVEY BOY SMITH 55: Stall suplex on Falcon Arrow; PAUL ROMA 236: Cocky pin on Armbar 01; PAUL ROMA 287: Small package on Chop Down; HERCULES 55: Stall suplex on Falcon Arrow; WARLORD 55: Stall suplex on Falcon Arrow; ZEUS 55: Stall suplex on Falcon Arrow; PAPA SHANGO 55: Stall suplex on Falcon Arrow; THE MOUNTIE 10: Small package on Chop Down; OWEN HART 15: Hurracanrana pin on Chop Down; OWEN HART 287: Northern lights suplex on Stall Suplex; DINO BRAVO 55: Stall suplex on Falcon Arrow; JIM BRUNZELL 15: Backslide pin on Chop Down; MR.USA TONY ATLAS 25: Stall suplex on Falcon Arrow; ROCKY JOHNSON 20: Small package on Chop Down


### Derived steps still without a compatible record

RICKY THE DRAGON STEAMBOAT 26: Arm dragon screw (342); MARTY JANETTY 36: Arm dragon screw (342); JIM BRUNZELL 41: Arm dragon screw (342)

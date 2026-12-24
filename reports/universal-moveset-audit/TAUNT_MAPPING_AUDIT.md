# Universal taunt mapping audit (Phase 1, 2026-12-24)

**Status: Source verified, not gameplay-verified.**

Slots:
- 227–230: standing taunts (the four stick flicks; 230 with SPECIAL lit);
- 231–234: further taunts the packer allows;
- 235: winning taunt;
- 224–226: entrance slots, reported separately.

These are confirmed by `wrestler_state_27_taunt` and `mod/src/story.c`.

## Root cause of the repeated "Angle 01" taunt

1. The converter gives a source taunt with no identical No Mercy taunt an own animation on a carrier. The carrier is the
   first compatible stock taunt in its ranking.
   - For actor-only taunts of record type 0 that is very often **14160 "Angle 01"** (Kurt Angle's kneeling taunt), or
     "Austin" and "Taunt 001".
2. The carrier is what is seen whenever own animations do not run (RUNTIME_CARRIER_INVESTIGATION.md). It is also what stock
   Edit Mode shows.
3. Hulkamania 2.0 replaced this path with native No Mercy taunts. The new code is gated to Hulkamania only, so Saturday Night,
   ECW and Monday Night Raw still use the old path.

So the repeated Angle taunt is a **generic carrier fallback**, not a source taunt that really is Angle's.
None of the audited taunt slots is an exact or closest match to an Angle taunt. Kurt Angle taunts are still not banned:
Phase 2 keeps one wherever it is the exact or closest motion.

## Current distribution (before Phase 2)

| | Saturday Night | ECW House Party | Hulkamania 64 Beta 2 (2.0) |
| --- | ---: | ---: | ---: |
| In-match taunt slots | 522 | 576 | 711 |
| Exact native taunt | 131 | 409 | 444 |
| Own animation on a carrier | 391 | 167 | 0 |
| Closest native taunt | 0 | 0 | 235 |
| Unresolved (slot empty) | 0 | 0 | 32 |
| On "Angle 01" | **194 (37%)** | 22 (4%) | 0 |
| On "Austin" | 100 | 86 | 0 |
| On "Taunt 001" | 50 | 47 | 0 |
| Distinct taunts seen if own animations fail | 31 | 81 | 122 |
| Share of the most frequent one | 37% ("Angle 01") | 15% ("Austin") | 10% ("Taunt 001") |

Records with at least one "Angle 01" taunt carrier:
- Saturday Night: 51 of 58.
- ECW: 10 of 64 (Rob Van Dam, Johnny Grunge, Raven, Axl Rotten, Jerry Lynn, Lance Storm, "Flyboy" Rocco Rock,
  Paul E. Dangerously, Bill Alfonso, Julio Dinero).

## Entrance slots (224–226)

| | Saturday Night | ECW House Party | Hulkamania 64 Beta 2 |
| --- | ---: | ---: | ---: |
| Entrance slots | 174 | 192 | 237 |
| Exact | 12 | 29 | 9 |
| Own animation on a carrier | 162 | 163 | 192 |
| Unresolved (empty) | 0 | 0 | 36 |

The entrance carriers are "Al", "NONE" and "GENERIC 01", which have neutral stock motions. Their visibility depends on the
same runtime condition. They are reviewed in Phase 2 but not changed without evidence.

## Phase 2 proposal (for the user's review)

Apply the accepted Hulkamania 2.0 order to every source, behind a new fix flag. The legacy output stays reproducible, as the
three-way repair requires.

1. Exact native taunt: unchanged where already exact.
2. A correctly working imported source taunt: kept only if the game log shows own animations run (see
   WINDOWS_USER_TEST_CHECKLIST.md).
3. Closest native taunt by motion:
   - `taunt_motion_similarity`: nine keys, circular joint distance, the same end-pose kind, frame counts within ×2;
   - a different No Mercy taunt for each source taunt of the same wrestler.
4. Character-appropriate stock taunt where several are equally close.
5. Manual review where nothing compatible exists. The slot is not given a generic taunt silently.

## After Phase 2 (implemented, `WM_HACK_MOVESET_V3`, commit b779b19; Source verified, not gameplay-verified)

The threshold was calibrated with `taunt_calibration()`: 436 stock taunt files, 94,822 pairs of different taunts, of
which 37,865 score above 0. Of those, 95.17% score ≤ 70 and 99.74% score ≤ 75, so **TAUNT_FLOOR = 75**.

| In-match taunt slots | Saturday Night (522) | ECW House Party (576) | Hulkamania 64 Beta 2 (695, 81 records) |
| --- | ---: | ---: | ---: |
| Exact native: before → after | 131 → **408** | 409 → 409 | 455 → 455 (2.0, unchanged) |
| Closest native: before → after | 0 → **114** | 0 → **150** | 240 → 240 (2.0, unchanged) |
| Own animation on a carrier: before → after | 391 → **0** | 167 → **17** | 0 → 0 |
| On "Angle 01": before → after | **194 → 0** | 22 → 8 | 0 → 0 |
| Closest-native confidence: ≥ 80 / 75–79 | 113 / 1 | 143 / 7 | 172 / 68 below 75 (2.0, accepted in game) |
| Review rows (closest native below 75: source animation kept) | 0 | 15 | — |
| Distinct taunts seen if own animations fail: before → after | 31 → 94 | 81 → 84 | 122 → 122 |
| Share of the most frequent: before → after | 37.2% (Angle 01) → 12.5% (Taunt 001) | 14.9% (Austin) → 8.9% (Taunt 008) | 9.6% → 9.6% |

ECW's 17 remaining own-animation taunts:
- 15 are review rows; their source animation plays when own animations run.
- 8 of those still have "Angle 01" as their carrier, because no closer encodable stock taunt passes the checks:
  - "Arms Up" of Raven (227, 228, 229), Lance Storm (230, 235) and Axl Rotten (227, 228, 229);
  - closest native taunt "Taunt 129" at 73, below the threshold.
- The other 7 review rows: "House Party" of Rocco Rock and Johnny Grunge (closest "Taunt 010", 67), and "Raven slouch"
  of Raven and Dudley Dudley (closest "Taunt 011", 74).
- 2 have no compatible native taunt at all.

These 15 are listed for the user's decision in UNRESOLVED_MOVE_REVIEW.md. "Angle 01" is not banned: it stays only where
nothing closer qualifies.

Entrance slots (224–226) are unchanged in Phase 2, as planned.

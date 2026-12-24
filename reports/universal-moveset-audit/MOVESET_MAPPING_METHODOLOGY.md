# Moveset mapping methodology (Phase 1 baseline, Phase 2 implementation, 2026-12-24)

## What the converter does today (Source verified, `ri_wmmoves.cpp` `WmHackMoveConverter::convert`)

For every source slot, the slot's legal No Mercy moves (the stock packer's lists) are filtered by:
- the same record type;
- the same continuation shape;
- whether each side has an animation pair;
- the same non-slot flags;
- encodability in the packed moveset (or a match-only path with an Edit Mode carrier).

The remaining candidates are ranked by:
1. the WrestleMania-to-No Mercy animation hash table (an identical animation);
2. shared derived steps;
3. the same normalised name.

The first candidate that `append_move` accepts wins:
- identical files → `identical_motion` (A);
- otherwise its animation is copied as an own move on that candidate → `source_animation` (B).

ECW adds an explicit exact pass and a near-twin pass (`near_pose_keys` ≥ 85%). Hulkamania taunts add the native exact and
closest pass (`taunt_motion_similarity`).

**Weakness found:** in the B path the candidate is the carrier, and it is the *first* legal one, not the most similar one.
Carriers are mechanically safe (same type, shape and flags) but often visually unrelated. Examples: Sleeper hold on
Blue Thunder Pin, Bulldog on Burning Hammer, and 194 Saturday Night taunts on "Angle 01".

## Matching hierarchy for Phase 2 (the user's tiers)

| Tier | Rule | Implementation |
| --- | --- | --- |
| A | Verified exact: keep. A wrong exact is repaired to the exact one. | Unchanged code path. Phase 2 also re-checks every B row against every legal candidate by animation bytes. A missed identical candidate becomes A. |
| B | A working imported source animation: keep. | Kept, and its carrier is re-chosen as the closest compatible motion (C ranking). The own animation still plays. Edit Mode and any fallback show a similar move. Whether B rows become native substitutes depends on the game log. |
| C | Closest verified native: same mechanics required. | Candidates must pass every check above, keep the submission bit (0x0400) and continuation shape, and end at the same level. Ranking uses per-role pose similarity over evenly spaced keys (`taunt_motion_similarity` generalised to both roles of paired moves), then end-pose kind, then frame-count ratio. |
| D | Character-appropriate among near-equals. | Only among candidates within a small margin of the best score: prefer the No Mercy move whose name matches the source name, then the wrestler's documented style (manual table, reviewed). Never overrides A. |
| E | Review. | Below the confidence floor: listed in the preview as "Gözden geçirme gerekli" with the best three candidates and their differences. The existing mapping is kept. |

## Confidence calibration

The thresholds come from real pairs, not guesses:
- **Positive set:** every A pair, identical by bytes (thousands per source). Each is scored against itself after a one-key
  offset, and against its own source animation in the other ROM.
- **Negative set:** pairs of different record types or different end-pose kinds.
- **Thresholds:**
  - auto-apply (C) only above the lowest score that separates the sets with no negative example;
  - D tie margin: within 3 points of the best;
  - E: everything below the floor.
- The confidence distribution per source is published with Phase 2.

The Hulkamania 2.0 taunt scores (61–100) were accepted by the user in game. They are a data point, not a proof for other kinds.

## Limits

- Similarity is computed from joint angles only. Hit frames and sounds come from the record, which a C substitute takes from
  No Mercy's move.
- Paired moves are compared per role. Relative root motion between the two wrestlers is not compared, because it is not
  established in the data.
- No similarity score makes a move "exact". Exact means byte-identical.
- Monday Night Raw cannot be calibrated or audited without its ROM.

## As implemented in Phase 2 (`WM_HACK_MOVESET_V3`, commit b779b19)

The plan above was refined against the real data. **Where the two differ, this section is the record.**

- **Tier A:**
  - an identical candidate anywhere in the legal list is preferred;
  - the earlier carrier is kept first whenever it is identical, or whenever one of its derived steps is identical.
  - Result: 0 exact rows lost in 203 records × 2 profiles. 17 derived rows stay byte-identical but move to another stock
    move (3 SN, 14 Hulkamania), because their parent was repaired to its own exact match.
- **Tier B carriers:** ordered by these keys, in order:
  1. submission bit equal to the source's;
  2. not weak;
  3. same name, then a shared technique word (`technique_words`: name words minus numbers and words like
     "running"/"counter"/"drop"/"body");
  4. more identical derived steps;
  5. motion similarity: the mean `taunt_motion_similarity` of both roles, with a 10-point keep margin for the earlier
     carrier.
  - Weak means: no shared name or technique word, motion under 70, and no exactness gain.
  - Why this order: a first version ranked by motion alone. It swapped same-named carriers for unrelated ones (Missile
    Dropkick → Spinning Wheel Kick, Bearhug → Rolling Leg Lock), and moved holds to non-holds. The guards above remove
    those cases.
- **Tier C taunts:**
  - `taunt_motion_similarity` ≥ **75**, calibrated: 99.74% of unrelated stock taunt pairs score ≤ 75;
  - one native taunt per source taunt per wrestler.
  - Hulkamania keeps its 2.0 choice: scores 58–100, accepted in game.
- **Tier D:** the name and technique-word keys above. No hand-made per-wrestler table was needed for Phase 2. Movesets are
  not redesigned.
- **Tier E:** taunts below the floor keep the source animation and are marked `review`. Empty taunt slots get
  `review_candidates` and are never filled.
- **Carrier confidence** (per row): `same_name`, `same_technique_word`, `close_motion` (≥ 70) or `low`.
- **Monday Night Raw:** the code path is shared, but V3 is not enabled for it until real-ROM verification.

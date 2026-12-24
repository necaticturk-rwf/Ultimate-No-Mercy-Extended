# Moveset mapping methodology (Phase 1 baseline and Phase 2 plan, 2026-12-24)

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

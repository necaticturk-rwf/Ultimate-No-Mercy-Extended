# Test history

## Revenge VS hotfix 0.2.1

Six VS visuals, RAW fallback, controlled stale-venue reproduction, 25-to-42 handoff and the published installer GUI were checked. The actual Windows PC still needs a diagnostic run. [Evidence](../reports/revenge-nameplates/V0_2_1_VS_HOTFIX.md).

## Revenge Broadcast Graphics 0.2.0

The Rock versus Triple H was visually checked in all six arenas under Wine, plus long names and RAW fallback. The published GUI upgrade and rollback passed. [Evidence](../reports/revenge-nameplates/V0_2_0_VERSUS.md).

## Revenge Nameplates 0.1.1

Six shows reviewed in Wine. Verified companion geometry, real v0.1.0 migrations and rollback. See the [visual report](../reports/revenge-nameplates/V0_1_1_VISUAL_HOTFIX.md) for evidence and limits.

## Revenge nameplates

Local LLVM-MinGW x64 and Wine. Real-ROM fingerprint, normalization, extraction, preview digest, transaction and preservation tests passed. Six Rumble entrances, stock fallback, manual overrides, external opt-in and a missing asset checked. Windows hardware, teams, skips and user content remain open. [Evidence](../reports/revenge-nameplates/REGRESSION.md).

2026-12-14 · 54968e3472340068dcdac3fac438e4eafd2f7e0f · [Windows x64 CI passed](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49388722739). [Evidence and reproducible checks](../reports/ecw-house-party-arenas/REGRESSION.md).

- Source verified and conversion verified with authorized ECW, NM and WM2000 ROMs. The final regression preserved 587 files including 189 synthetic wrestler folders. Failure injection used the isolated development driver.
- In-game verified under Wine with upstream 0.87.0. Seven CPU singles starts, seven stage checks and seven rear wall diagnostics. Selected entries on the scrolling menu, sampled tag, Hardcore, Custom Story and multi-match changes. The 21 gameplay log checks are in qa/ecw_arenas.py.
- Build verified. Downloaded the release. Both Windows binaries ran under Wine. GUI batch and undo preserved 4,318 existing files. Windows CLI passed the real fixture and refused undo with the game open. No test used the player's actual installation. Native Windows and mixed Revenge layouts remain open.

## Release verification · 2026-12-15

[Run 49463175501](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49463175501) passed for d4090d75b8a7dd5b42dd6a81b0f81479a5513718. Verified all 23 files against the separate Actions artifact and retested the released CLI and GUI. The Win32 smoke check verified three tabs and six unchecked rows. An early Start press skipped the Nitro entrance. The tag driver did not provide a complete two-name visual check. All six released profiles reached play with THE ROCK and HOLLYWOOD HOGAN. One timed SuperBrawl shutdown stalled in Wine, then passed on repeat. A 14-file rollback restored WWF captions on restart. See [updated results](../reports/revenge-nameplates/REGRESSION.md).

# Current task

**Hulkamania 64 - Beta 2 Release: selective wrestler and arena importer**

| Field | Value |
| --- | --- |
| Started | 2026-12-13 |
| Branch | `claude/nice-galileo-hjfu67` (suggested name: `feature/hulkamania64-beta2-selective-importer`; the session branch is used because the cloud session may push only there) |
| Base | `feature/ecw-house-party-sk-v1-2-roster` @ 67828f5 |
| Pull request | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/3 (open, not merged) |
| Source ROM | private release `hulkamania64-beta2`, asset `Hulkamania.64.-.Beta.2.Release.z64` |

## Phase status

| Phase | Status |
| --- | --- |
| 0 Repository audit and project memory | Done |
| 1 ROM analysis | Done for fingerprint, file tables, roster and arena names. Hook code: Blocked. |
| 2 Adapter and GUI | Implemented, Build verified. Windows run pending. |
| 3 Wrestler pilot | Moveset: Experimental (81/82). Model/costume/portrait: Blocked. |
| 4 Arena pilot | Blocked |
| 5 Selective multi-import | Flow implemented. Hulkamania installs are refused until 3/4 are unblocked. |
| 6 Windows build and release | Build verified. CI run success; prerelease https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-b519d8744417 |

## Next steps (in order)

1. Done 2026-12-22: the user ran the CI package (arena-only selection, nothing installed, ECW unaffected). Remaining: a wrestler-selection run and a fresh earlier-source import. Originally: the user runs the CI package on Windows. Check:
   - the scan works;
   - the tabs, filters and review appear;
   - the earlier sources still list and import.
2. Reconstruct the Expansion Pak hook body for select hook 0x800F6460 → 0x8041E9D0, then the 9 match-loader hooks.
   Method: ROM_ANALYSIS.md §8.
3. Add a runtime-roster variant of `WmHackSource::capture` (the static 0x800411B0 lookup fails for expansion slots).
4. Pilot one wrestler end-to-end in staging. Owen Hart (expansion) and Hulk Hogan (base) are good candidates.
   Only then set `importable=true` for verified entries.
5. Resolve the arena tables for slots 2–6 against WrestleMania 2000. Then decide the compatibility level.
6. Add GUI rollback for a finished import session.

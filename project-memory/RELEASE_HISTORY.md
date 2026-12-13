# Release history

The Windows packages are built by `.github/workflows/windows-x64.yml`. Release ZIPs contain the importer, the CLI,
documentation and licences. They never contain ROMs or extracted game assets.

| Date | Tag | Content | Commit | Link | Status |
| --- | --- | --- | --- | --- | --- |
| 2026-12-09 | `combined-polish-v2-fad86f4cfd66` | Combined MNR + Saturday Night polish v2 importer (`Ultimate-No-Mercy-Importer-Windows-x64.zip`) | fad86f4 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/combined-polish-v2-fad86f4cfd66 | Build verified (CI); validation reports in `reports/combined-polish-v2/` |
| 2026-12-09 | `ecw-house-party-sk-v1.2-67828f5bef2f` | ECW House Party SK v1.2 roster importer (`Ultimate-No-Mercy-Importer-Windows-x64.zip`) | 67828f5 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/ecw-house-party-sk-v1.2-67828f5bef2f | **Last released working importer.** Validation in `reports/ecw-house-party-sk-v1-2/` |
| 2026-12-11 | `nmu-cutscene-lab-phase2` | NMU Cutscene Lab phase 2 toolkit (separate track) | f1a202b | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/nmu-cutscene-lab-phase2 | Separate project area |
| 2026-12-13 | `hulkamania64-beta2-importer-<sha12>` (created by CI on push) | Hulkamania 64 Beta 2 selective catalog preview (`Ultimate-No-Mercy-Importer-Hulkamania64-Beta2-Windows-x64.zip`) | see DEVELOPMENT_HISTORY | see DEVELOPMENT_HISTORY | Pending CI result at the time of writing |

## Game baseline

- Upstream Ultimate No Mercy v0.87.0, tag `v0.87.0` at `7d2809d550102165414fc67d18c741c4822b5d3b`.
- The importer packages extend an existing 0.87.0 installation. The game is not reinstalled.

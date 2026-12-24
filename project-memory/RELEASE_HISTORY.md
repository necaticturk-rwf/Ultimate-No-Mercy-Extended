# Release history

The Windows packages are built by `.github/workflows/windows-x64.yml`. Release ZIPs contain the importer, the CLI,
documentation and licences. They never contain ROMs or extracted game assets.

| Date | Tag | Content | Commit | Link | Status |
| --- | --- | --- | --- | --- | --- |
| 2026-12-09 | `combined-polish-v2-fad86f4cfd66` | Combined MNR + Saturday Night polish v2 importer (`Ultimate-No-Mercy-Importer-Windows-x64.zip`) | fad86f4 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/combined-polish-v2-fad86f4cfd66 | Build verified (CI); validation reports in `reports/combined-polish-v2/` |
| 2026-12-09 | `ecw-house-party-sk-v1.2-67828f5bef2f` | ECW House Party SK v1.2 roster importer (`Ultimate-No-Mercy-Importer-Windows-x64.zip`) | 67828f5 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/ecw-house-party-sk-v1.2-67828f5bef2f | Superseded as last working importer by 2.0.1. Validation in `reports/ecw-house-party-sk-v1-2/` |
| 2026-12-11 | `nmu-cutscene-lab-phase2` | NMU Cutscene Lab phase 2 toolkit (separate track) | f1a202b | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/nmu-cutscene-lab-phase2 | Separate project area |
| 2026-12-13 | `hulkamania64-beta2-importer-b519d8744417` | Hulkamania 64 Beta 2 selective catalog preview (`Ultimate-No-Mercy-Importer-Hulkamania64-Beta2-Windows-x64.zip`, SHA-256 `1be114f02c6debd7dbe6b9b763e9386f724ecccf675a3efe0709c379ea1726b2`) | b519d87 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-b519d8744417 | Build verified (CI success). Prerelease. User tested 2026-12-22 (catalog, arena selection). Superseded by 0e96970. |
| 2026-12-22 | `hulkamania64-beta2-importer-0e96970ad2f3` | Hulkamania wrestler import (79/82 importable, partial; arenas catalog only), SHA-256 `c1bdc0f915b2d3bed583ccf48821d9fb1a189471c37429eef78994db5f303351` | 0e96970 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-0e96970ad2f3 | Build verified (CI run 51077378905). Prerelease. 13 files, no ROM data. Windows and in-game test pending. |
| 2026-12-23 | `hulkamania64-beta2-importer-eba7d232626c` | Hulkamania importer 2.0 accuracy update (skin/hair/face fix, native taunts, existing-install repair; arenas not added), SHA-256 `349f620184a84f8a8805ebf485b1db3db512b317bc5616b3b2f2c8834c79490e` | eba7d23 | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-eba7d232626c | Build verified (CI run 51204516192). Prerelease. 13 files, no ROM data. **User tested 2026-12-23: the repair FAILED** (silent close; fixed in 2.0.1). |
| 2026-12-23 | `hulkamania64-beta2-importer-288c65b0118f` | Hulkamania importer **2.0.1** repair crash hotfix (diagnostics, progress/stop, crash guards, hash report), SHA-256 `14e834d2d049a7e77cbef2c7c9e3b4fb4674b22c52c4d13b3d159cb0e80cd2c2` | 288c65b | https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/hulkamania64-beta2-importer-288c65b0118f | Build verified (CI run 51404091705; Windows repair 72/72, window 14/14). Prerelease. 13 files, no ROM data. **User tested, approved (reported 2026-12-24)**: repair applied, corrections visible in game. **Last released working importer.** |

## Game baseline

- Upstream Ultimate No Mercy v0.87.0, tag `v0.87.0` at `7d2809d550102165414fc67d18c741c4822b5d3b`.
- The importer packages extend an existing 0.87.0 installation. The game is not reinstalled.

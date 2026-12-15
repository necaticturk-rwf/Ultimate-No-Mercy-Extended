# Development history

## 2026-12-15 · Revenge visual hotfix

[Windows x64](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49522900572) · [v0.1.1](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/revenge-nameplates-v0.1.1-6ea1293cf45f) · continued PR #6 at 6ea1293cf45f from 5eaa8708. See [scope and evidence](../reports/revenge-nameplates/V0_1_1_VISUAL_HOTFIX.md).

## 2026-12-15 · feature/arena-based-entrance-nameplates

Base feature/ecw-house-party-full-arena-importer at 77b10c4662039bd7dd28cdc70f4badcd0c980c0f. Implementation and release commit d4090d75b8a7dd5b42dd6a81b0f81479a5513718. [PR #6](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/6) targets that ECW branch. No merge.

The 0.87.0 game loader can load a native library at the frame queue. This avoided a replacement game EXE. The isolated İsimlikler tab generates six original Revenge profiles locally. Existing roster and arena installations do not need conversion. See [trace](../reports/revenge-nameplates/ROM_ANALYSIS.md) and [tests](../reports/revenge-nameplates/REGRESSION.md).

## 2026-12-14 · feature/ecw-house-party-full-arena-importer

Base feature/ecw-house-party-sk-v1-2-roster at 67828f5bef2f9fcae4069444901cabd76096a64b. Last working implementation 54968e3472340068dcdac3fac438e4eafd2f7e0f. [PR #5](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/5) targets the roster branch. No merge.

Changed tools/romimport/native, ri_wmarenas.cpp, ri_wmvenues.h, Windows x64 packaging, Turkish guide and reports. Converted seven ECW arenas, implemented isolated batch import and undo. Follow-up adds qa/ecw_arenas.py and records validation. No packaged source changes in that follow-up.

[Windows CI passed](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49388722739). [Release](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/ecw-house-party-arenas-v1.2-54968e347234). See [QA](TEST_HISTORY.md) and [published ZIP](RELEASE_HISTORY.md). WM2000 is required. Validate mixed layouts and camera and collision edges on Windows next. Investigate independent preview and file bindings as in ROADMAP.md.

# Development history

## 2026-12-14 · feature/ecw-house-party-full-arena-importer

Base feature/ecw-house-party-sk-v1-2-roster at 67828f5bef2f9fcae4069444901cabd76096a64b. Last working implementation 54968e3472340068dcdac3fac438e4eafd2f7e0f. [PR #5](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/pull/5) targets the roster branch. No merge.

Changed tools/romimport/native, ri_wmarenas.cpp, ri_wmvenues.h, Windows x64 packaging, Turkish guide and reports. Converted seven ECW arenas, implemented isolated batch import and undo. Follow-up adds qa/ecw_arenas.py and records validation. No packaged source changes in that follow-up.

[Windows CI passed](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/actions/runs/49388722739). [Release](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/releases/tag/ecw-house-party-arenas-v1.2-54968e347234). See [QA](TEST_HISTORY.md) and [published ZIP](RELEASE_HISTORY.md). WM2000 is required. Validate mixed layouts and camera and collision edges on Windows next. Investigate independent preview and file bindings as in ROADMAP.md.

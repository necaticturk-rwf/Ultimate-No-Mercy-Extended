# Importer 2.0 repair crash: root cause and the 2.0.1 hotfix

Date: 2026-12-23. Branch `claude/nice-galileo-hjfu67`. Base: 2.0 (eba7d23).

## The user's test (2.0, real Windows): FAILED

1. The user opened importer 2.0, selected the game folder and pressed "Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle".
2. The importer worked for a while, then the window closed.
3. No preview, no question, no message and no log appeared.
4. Skin tones and taunts in the game were unchanged.

## Root cause: Source verified, and reproduced with 2.0's code on a real 2.0 report

The preview was computed, and then the window crashed while it wrote the preview text.

1. The repair worker (`preview_hulkamania_repair`) runs for minutes. This is the "worked for a while" part. It converts
   every installed wrestler twice and finishes without error.
2. It posts the report to the window. `receive()` → `show_preview()` runs first, before any message box.
3. `show_preview()` reads each pack row as `group.at("profile")`. The regular rötuş report has that field
   (`roster_polish.cpp`, polish preview). The repair report built its pack row without it:
   `{"source", ...}, {"source_roster", ...}, {"installed", ...}`.
4. `nlohmann::ordered_json::at` throws `out_of_range` 403. This happens in the GUI thread, inside the window
   procedure. Neither `dispatch()` nor the message loop nor `wWinMain` had a `try`.
5. The exception unwinds through `DispatchMessageW` out of `wWinMain`. `std::terminate` then ends the process. A
   `-mwindows` program shows nothing when this happens.

Evidence:

| Check | Result |
| --- | --- |
| 2.0 source, `importer_window.cpp` `show_preview` | `group.at("profile")` is unconditional. The repair `packs` row in `roster_polish.cpp` has no `profile`. |
| 2.0's JSON reads replayed (`old_gui.cpp`, cloud) on a real repair report from 2.0 with the real ROM (`hulkamania-repair-preview` on a 5-wrestler installation) | `[json.exception.out_of_range.403] key 'profile' not found` |
| The same reads on a 2.0.1 report | no exception |
| Windows runner: `test_wndproc_exception.ps1` (the importer's compiler and flags; a window that throws this exception from its window procedure) | CI run 51404091705: the unguarded window ended by itself with exit code 0xC0000409 (fail-fast after `std::terminate`), no message; the guarded window survived and exited with 42. |
| Why the Linux tests missed it | The 27 scenarios drove the backend through a CLI-style driver. The window's text code never ran. |

Other risks found and fixed with it. None is shown to have caused this crash.

- `repair_hulkamania_wrestler` read `want["records"]` and `want["slots"][slot]` on `const` JSON.
  - A missing key or a short array there is undefined behaviour; with assertions on, the process aborts.
  - These reads now go through `slot_at` and `record_at`, and the generated move sets are checked first.
- The worker caught only `std::exception`. Anything else, including `std::bad_alloc` thrown through code that does not
  derive it, would also have ended the process.
- `show_preview` printed old and new values with `dump()`. That throws on invalid UTF-8; the replacement error handler
  is now used.

Ruled out:

- The ROM, the conversion and memory. The regular import of the same 34 wrestlers worked on the user's PC.
- Peak memory of the repair. The cloud real-ROM preview of four wrestlers used 244 MB. Staged bytes are about 1.1 MB per
  wrestler.

## Could the failed attempt have changed the user's files? No

- `start_preview`, `inventory`, `discover` and `repair_hulkamania_wrestler` only read the installation.
- The regenerated outputs are written to `%TEMP%\unm-hulkamania-repair-*`. `TempFolder` removes it, but the crash
  skipped that destructor, so such folders may be left in `%TEMP%`. They contain converted assets; deleting them is safe.
- Files are written only after the user confirms the preview: `apply_roster_polish` → `write_transaction`, which takes a
  backup, journals, reads back and rolls back. The crash happened before the preview appeared, so nothing was confirmed.
- This matches what the user saw: the wrestlers were unchanged in the game.

## What 2.0.1 changes

- **Preview text** (`preview_text.cpp`). The text is now made outside the window, and every read tolerates a missing
  or differently typed field. The window, `ri_cli preview-text` and the tests all use it. The repair report now has
  `profile`.
- **No silent exit.**
  - `dispatch()` catches every exception: it logs it, shows a Turkish message, and the window stays open.
  - The worker catches `bad_alloc` and `...` as well.
  - `SetUnhandledExceptionFilter` and `std::set_terminate` write a crash line to the open log (or `importer-crash.log`
    beside the exe) and show a message.
- **Diagnostics.**
  - Location: `<oyun>\import-reports\diagnostics\repair-preview-*.log` and `repair-apply-*.log`.
  - Every line is flushed to the operating system as it is written.
  - Content:
    - version, commit, Windows version and architecture, game folder;
    - the selected IDs, the ROM check, the number of wrestlers detected;
    - per wrestler: start, conversion, comparison, the number of updates and conflicts, memory;
    - every file written during apply, the backup folder, the rollback result, and a `FINAL` line.
  - The log holds no ROM bytes, no tokens and no credentials.
- **Progress and cancel.**
  - The status line shows `n/34 · name · phase · %`, and the progress bar moves.
  - During the scan the repair button becomes "Onarım taramasını durdur". Stopping happens before anything is written.
  - The other buttons stay disabled, so a second run cannot start.
  - Work stays sequential: one temp folder at a time.
- **Masking check.**
  - The preview reports a `wrestler.override.json` that sets `model`, `looks`, `moveset`, `photo`, `photos` or
    `costumes`, and an `hd.bin`.
  - Either one can keep the corrected values from showing in the game.
  - These files are never changed.
- **Exact file report.** The preview lists every file with its action (update, add or delete), its installed SHA-256
  and its corrected SHA-256.
- **Test hooks.** These are used only by the Windows CI and are never set in normal use:
  - `ri_cli hulkamania-repair-fixture` writes a synthetic installation;
  - `--fixture` and `UNM_IMPORTER_TEST_REPAIR_FIXTURE` read test outputs instead of the ROM;
  - `UNM_IMPORTER_TEST_FAIL_AFTER_FILES` and `UNM_IMPORTER_TEST_EXIT_AFTER_FILES` fail the apply, or end the process,
    in the middle of an update.
- **Unicode paths in `ri_cli`.** Every `fs::u8path` now reads the UTF-8 command line. In 2.0 it read ANSI bytes, so
  Turkish letters in paths broke. The older commands that read ANSI paths are unchanged.

## Tests

- Linux (POSIX shim, not Windows):
  - the 27 earlier real-ROM scenarios: 27/27;
  - the synthetic installation: 72/72;
  - `test_repair_windows.ps1` against a Linux stand-in: 69/72. The 3 Linux-only failures are no file locks and no
    "Windows" in the version line.
- Real ROM, the four reported wrestlers: the hashes the repair would write match a fresh 2.0 import of the same
  wrestlers. Counts per wrestler, with conversion.json (a report only) excluded:

  | Wrestler | Files matching | Old files removed |
  | --- | --- | --- |
  | Tony Atlas | 28 | 14 |
  | Rocky Johnson | 21 | 10 |
  | Adrian Adonis | 21 | 14 |
  | Junkyard Dog | 24 | 13 |

- Windows runner: `test_repair_windows.ps1`, `test_wndproc_exception.ps1` and `test_importer_gui.ps1` (window automation
  on the packaged exe). See REGRESSION_TEST_REPORT.md and the CI run.

Status: Implemented. Build verified (CI run 51404091705: repair 72/72, window 14/14). **Awaiting physical Windows test** by the user. Not In-game verified.

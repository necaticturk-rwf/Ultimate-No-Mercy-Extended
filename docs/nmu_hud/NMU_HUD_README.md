# NMU Live HUD System • Phase 1

Recent Form is an English lower third for two participants. Data comes from a local sample.
It stays the same for every match until you edit the JSON and restart. There is no network
connection, match history tracking or No Mercy Universe integration.

## Try the Windows x64 test package

1. Extract the whole ZIP to a new writable folder. Leave your game installation untouched.
2. On Windows 10/11 with Direct3D 12, run `NMU_Preview.exe`. You should see a
   synthetic arena labelled **DESIGN MOCKUP**. No ROMs or game files are needed.
3. Press **F5** to bring up Recent Form. Hold it, release and press again to dismiss.
   Resize the window, press F11 for fullscreen and Esc to exit.
4. In PowerShell in the extracted folder, run `.\NMU_Test.exe assets/nmu_hud` for
   the stock sample checks. Expected warnings come from deliberately broken inputs.
   Run `.\NMU_Preview.exe --check-input` for the SDL event test. Both return 0 on success.
   To inspect edited data without a GPU, use
   `.\NMU_Test.exe assets/nmu_hud panel.png` with a new output filename.

These are diagnostic executables. The preview uses the game's D3D12 backend with a
synthetic frame. It cannot add a HUD to an older game EXE. Only an integrated build
can verify real CPU matches, F2 interaction, OBS Game Capture or save compatibility.

## Use the integrated build

Already built Phase 1 on Windows? See the [incremental update and rollback guide in Turkish](GUNCELLEME_TR.md).

For the offline Windows kit and local generation from an installed 0.87.0 game, see
[Windows instructions in Turkish](WINDOWS_YEREL_DERLEME.md). The kit builds the game on the player’s PC.

From an existing Windows development tree with the private prerequisites in
`PUBLISHING.md`, build the mod with `.\build_mod.ps1`, then run `.\build_exe.ps1`.
CMake stages `assets/nmu_hud` beside `exe/build/Ultimate No Mercy.exe`.
Use that new executable and its HUD asset folder in a **separate matching test installation**
with your own game content. The usual release packager also picks up this folder.
No changes to settings or controllers are needed. Start a CPU vs CPU match, wait for
the bell, press F5 and follow `NMU_HUD_TEST_PLAN.md`. The built-in operator menu is F2.

The public checkout lacks generated game files including RecompiledFuncs, the built mod
and inputs for the AOT step. It also needs the project's FFmpeg build. The HUD test ZIP
excludes the game, private inputs and ROMs. Source and design boards are in
[the feature branch](https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended/tree/feature/nmu-live-hud).

## Settings and local data

Both files live in `assets/nmu_hud` relative to the executable. Back up edits before
replacing that folder. Restart after edits. Neither program writes to these files.

| nmu_hud_config.json | Default | Supported values |
|---|---|---|
| enabled | true | Boolean |
| recent_form_hotkey | F5 | F1–F12 except F2 and F11. Use an unbound key. |
| opacity | 1 | 0–1 |
| scale | 1 | 0.25–2, capped by the available width |
| position | bottom_center | bottom_center or top_center |
| margin | 54 | 0–300 design pixels |
| animation_enabled | true | Boolean |
| animation_duration_ms | 250 | 0–2000, zero for immediate display |

`nmu_live_data.json` uses integer schema_version 1, nonblank string show_id and
match_id and exactly two participants. Each needs wrestler_id and wrestler_name
(nonblank strings, up to 96 UTF-8 bytes) and recent_results (0–5 items, left to right).
Use W, L, D, NC or null. An empty string or unfilled trailing slot is also neutral.
Only wins and losses count toward the summary. Names display in uppercase ASCII,
with a question mark for unsupported characters and ellipsis for long names.

Missing configuration uses defaults. Missing data, malformed files, unsupported keys
or unreadable required graphics disable the panel for this run. Look for `[nmu]` in
the log. Restore the sample files and restart. To switch off just the HUD, set
`enabled` to false.

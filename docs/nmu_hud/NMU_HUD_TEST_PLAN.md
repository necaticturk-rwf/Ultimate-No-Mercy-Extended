# Phase 1 test plan

## Automated checks

From the repository root on Linux with GCC and C++20, run the following.

```sh
cd exe/WWFNoMercyRecomp
g++ -std=c++20 -O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Isrc/main -Ilib/N64ModernRuntime/thirdparty src/main/nmu_hud/*.cpp \
  src/main/lodepng/lodepng.cpp ../../tools/nmu_hud/test.cpp -o /tmp/nmu_test
/tmp/nmu_test assets/nmu_hud
/tmp/nmu_test assets/nmu_hud /tmp/recent_form.png
```

The suite checks the stock sample, partial histories, all five indicators, missing
and broken inputs, config bounds, font composition, match gating, repeated input,
1,000 toggles, texture reuse, fade and geometry at all six picture shapes. It checks
the frame commands before GPU submission. Invalid-file cases write only to a new
temporary directory. Log warnings are intentional.

On Windows with the repository's toolchain, run
`python tools/nmu_hud/build_windows.py ..\nmu-test` from the root. Supply
`--llvm`, `--dx` and `--sdl` for alternative llvm-mingw, DirectX-Headers and SDL2
development roots. The output folder must be new. Native Windows builds run the
component suite and SDL dummy-driver test. Cross builds only create the executables.
Use the README for manual diagnostic controls.

On a DXGI host, run `python tools/nmu_hud/render_check.py ..\nmu-test`.
The diagnostic sends F5 taps via SDL. The backend's native screenshot path
reads back the synthetic scene before, during and after display. The check compares
the restored background, looks for text on both sides and samples the ten result
colours. A host without a D3D12 device or swap chain reports a warning and skips
this check. Check the workflow summary for the actual outcome.

## Required in a full Windows game build

Record source SHA, resolution, F2 picture shape, renderer, result and evidence for
each row. These checks are **pending** until someone runs the integrated build.

| Check | Expected result |
|---|---|
| Start the game with a separate test profile, visit menus and attract mode | Normal boot, no overlay. F5 has no effect outside a match. |
| Start CPU vs CPU. After the bell press F5, hold for 3 seconds, release and tap again | One 250 ms entry, no key repeat. Second press hides immediately. Timer, AI movement, audio and camera keep going. |
| Inspect both participants | KURT ANGLE W W L W W, 4 WINS / 1 LOSS. CHRIS JERICHO L W W L W, 3 WINS / 2 LOSSES. Original logo readable. |
| Try controller and keyboard gameplay and F2, including rebinding | No captured input. F2 keeps its usual pause and its own picture. Return with the HUD hidden. |
| Toggle 100 times, replay, finish or quit, then play three more matches | No hang, stale panel, growth in HUD textures or loss of F5 response. |
| Resize, change fullscreen and picture shape, try 720p, 1080p, 4K and ultrawide | Correct proportions, stable safe area, no camera movement of the panel. Check existing HUD visibility. |
| Record the game process with OBS Game Capture | HUD and match in the same capture, including after a resize. Check CRT and HDR separately. |
| Edit sample, restart with D, NC, null and long names. Then try missing/broken JSON or missing plate | Correct new values or disabled HUD with normal game startup. No stale fallback stats. |
| Set enabled false, compare controls and saves with a clean baseline | Standard game behavior. Confirm no HUD writes to profiles, roster, arena or content folders. |

The design boards and the standalone test scene are illustrative. Neither establishes an in-game pass.

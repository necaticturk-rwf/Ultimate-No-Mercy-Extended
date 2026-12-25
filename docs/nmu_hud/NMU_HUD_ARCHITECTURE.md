# Native HUD architecture

## Integration points verified in the source

| Area | Evidence | Phase 1 decision |
|---|---|---|
| Renderer | Port CMakeLists and `src/main/arcade_view_gpu.h` | RT64 and recompui were removed. The native reader feeds D3D12 by default on Windows and optionally Vulkan. The headless path has no output. |
| Existing overlays | `mod/src/draw.c` builds F3DEX2 lists with an 8×8 font. `flush_menu` replaces the picture. `mod/src/logic.c` sets NM_MATCH_PAUSED and masks controls when op_open. | Leave the operator menu, mod, memory writes and pause logic alone. |
| Input | `main.cpp` creates the game window. `recompinput/src/input_events.cpp` polls SDL events. F2 is in the mod's watched keys, F11/Alt+Enter in the host. No default F5 action found. | Install a passive SDL event watch for the game window. Ignore repeat, modifiers, other keys and controllers. Custom player bindings still receive their events. |
| Match | `match_running()` in `mod/src/logic.c`, constants in `mod/src/arcade.h`, word order in `main.cpp::arcade_speed_policy` | Use mode -2 and a frame counter other than 0xFFFF. Exclude -6 attract demos. The pre-existing Frame::in_match only means a target-0 draw exists. |
| Debugging | `arcade_view.cpp` and `arcade_view_d3d12.cpp` implement WCW_VIEW_TRACE and WCW_NATIVE_SHOTS. | Keep their normal handover and output. The HUD should appear in native captures. OBS still needs a live test. |
| Packaging | `build_exe.ps1`, port CMake POST_BUILD, `deploy.ps1`, `tools/release/make_package.ps1` | Link HUD sources into the game and ship the asset directory. An explicit list covers generated graphics in the repository and package audits. |

## Runtime

1. At game window creation, `nmu_hud/input.h` initializes the singleton from
   `arcade::program_folder()/assets/nmu_hud`. The headless mode skips initialization.
   `data.cpp` validates bounded JSON using the port's nlohmann library. Only schema 1
   Recent Form is registered in the manager. A failed load leaves the panel inert.
2. `recent_form.cpp` checks PNG sizes and dimensions with the existing LodePNG,
   measures glyphs, derives summaries and composites participant text and result
   tiles once into a 1600×220 RGBA buffer. No files or JSON are read by the draw loop.
3. SDL passes eligible key-down edges to an atomic counter. The native frame builder
   alone owns animation state, panel pixels, texture ID and frame vectors. Multiple
   presses between frames are consumed by parity. No callback modifies input or RDRAM.
4. `capture_frame` samples NM_MODE (0x800457A0) and NM_MATCH_FRAMES (0x801532C0)
   using the reader's word and swapped halfword accessors. F2's `replace_frame`
   clears eligibility. A non-match picture resets visibility and discards pending taps.
5. In `frame_begin`, after edge adjustment and before the handover lock, `Hud::append`
   adds a single target-0 indexed quad at the end of the visible frame. Matrix zero
   is the identity installed by `read_list`. The vertices' old and new positions
   coincide. Depth and culling are disabled. The existing combiner samples RGB and
   multiplies texture alpha by the animated opacity. MSAA resolve and optional CRT/HDR
   processing follow, then presentation in the game's own swap chain.
6. The first visible frame moves the buffer into `fresh_tex_` with a unique
   `next_tex_` ID outside the game texture eviction map. Standard handover preserves
   uploads if the frame is dropped. The backend keeps this single texture until exit.
   Reopening the panel never reloads the data or creates another texture.

The picture shape sets a virtual width of 1080 × aspect. Uniform scale fits the
1920×1080 reference inside that picture. The quad cancels the backend's 4:3
correction so the panel retains its aspect in all six F2 shapes. Window size and
letterboxing remain the backend's responsibility.

## Boundaries

The ROM-free diagnostic in `tools/nmu_hud/preview_win.cpp` uses the same input
watch, manager and Windows backend. A synthetic frame replaces the game only in
that test target. Unused game hook dependencies abort if accidentally reached.
No test entry points or synthetic scenes are linked into the game. The tests
cannot validate an actual match, GPU compatibility or capture from the game.

A new panel can supply its own validated input and RGBA composition while sharing
the SDL watch, visibility policy and frame submission. Phase 1 has one panel, one
hotkey and one startup snapshot. No poller, HTTP endpoint or Universe application
changes are involved.

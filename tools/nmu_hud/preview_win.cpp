// ROM-free D3D12 diagnostic. This feeds a synthetic scene to the unmodified
// Windows picture backend. It cannot attach to another process or play a match.
#define SDL_MAIN_HANDLED
#include "nmu_hud/input.h"
#include "arcade_view_gpu.h"
#include "arcade_platform.h"
#include "arcade_media.h"
#include "lodepng/lodepng.h"
#include "librecomp/overlays.hpp"
#include <fstream>
#include <thread>

// No game services in the diagnostic. The renderer still queries these.
namespace ultramodern { void quit() { std::quick_exit(1); } }
namespace arcade { std::string shown(const std::filesystem::path&) { return {}; } }
std::shared_ptr<const arcade_media::Picture> arcade_media_video_picture() { return {}; }
std::vector<std::filesystem::path> arcade_wrestlers_hd_pictures() { return {}; }

// Link dependencies of the display-list reader (arcade_view.cpp). This
// diagnostic supplies finished Frames, so none of its game hooks may run.
uint64_t total_vis = 0;
std::atomic_int wcw_viswaps_total{0};
namespace ultramodern {
uint32_t get_speed_multiplier() { std::abort(); }
uint64_t game_ticks_now() { std::abort(); }
}
namespace recomp::overlays {
void register_base_export(const std::string&, recomp_func_t*) { std::abort(); }
}
bool nm_headless() { std::abort(); }
extern "C" bool wcw_rt_camera_proj(float*) { std::abort(); }
bool arcade_media_video_on() { std::abort(); }
bool arcade_texpacks_apply(uint64_t, uint32_t&, uint32_t&, std::vector<uint8_t>&) { std::abort(); }

using namespace arcade_view;

static int check_input(SDL_Window* window) {
    // Exercise the actual SDL watch. All key events must still reach the queue.
    int next = HD_MEN * 6;
    auto key = [&](SDL_Scancode sc, bool repeat, bool shown) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.windowID = SDL_GetWindowID(window);
        e.key.keysym.scancode = sc;
        e.key.repeat = repeat;
        if (SDL_PushEvent(&e) != 1 || SDL_PeepEvents(&e, 1, SDL_GETEVENT, SDL_KEYDOWN, SDL_KEYDOWN) != 1)
            return false;
        Frame f;
        nmu::hud().append(f, f.fresh, next, true, SHAPES[1], 0);
        return e.key.keysym.scancode == sc && f.draws.size() == size_t(shown);
    };
    return key(SDL_SCANCODE_F2, false, false) && key(SDL_SCANCODE_F5, false, true) &&
           key(SDL_SCANCODE_F5, true, true) && key(SDL_SCANCODE_F5, false, false) ? 0 : 1;
}

int main(int argc, char** argv) {
    const bool smoke = argc == 2 && std::string(argv[1]) == "--check-input";
    const bool capture = argc == 2 && std::string(argv[1]) == "--check-render";
    int step = 0;
    SDL_SetMainReady();
    if (smoke) SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    auto* window = SDL_CreateWindow("NMU Live HUD | Design mockup | F5 toggle | F11 fullscreen | Esc exit",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE);
    auto dir = arcade::platform::executable_path().parent_path();
    if (!window || !nmu::start(window, dir)) {
        if (!smoke) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "NMU test",
            "Check assets/nmu_hud and confirm the HUD is enabled.", window);
        return 1;
    }
    if (smoke) return check_input(window);

    std::ifstream file(dir / "stage.png", std::ios::binary);
    std::vector<u8> png((std::istreambuf_iterator<char>(file)), {});
    NewTex stage{};
    stage.id = HD_MEN * 6;
    if (lodepng::decode(stage.rgba, stage.w, stage.h, png) || stage.w != 1920 || stage.h != 1080) return 1;
    int next = stage.id + 1;
    mode_ = 3;
    pic_shape = 1;
    pic_smooth = 0;
    // backend_run is process-lifetime in the game. End the test process with
    // its window, without running destructors under the active render thread.
    std::thread([] { backend_run(); std::quick_exit(1); }).detach();
    bool full = false;
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) std::quick_exit(0);
            if (event.type != SDL_KEYDOWN || event.key.repeat) continue;
            if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) std::quick_exit(0);
            if (event.key.keysym.scancode == SDL_SCANCODE_F11) {
                full = !full;
                SDL_SetWindowFullscreen(window, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
            }
        }
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (!have_ready_) {
                // render_check.py enables the backend's one-shot-per-update QA
                // mode. Consumption of a fifth frame fences the fourth BMP.
                if (capture && step == 5) std::quick_exit(0);
                if (capture && (step == 1 || step == 3)) {
                    SDL_Event tap{};
                    tap.type = SDL_KEYDOWN;
                    tap.key.windowID = SDL_GetWindowID(window);
                    tap.key.keysym.scancode = SDL_SCANCODE_F5;
                    if (SDL_PushEvent(&tap) != 1) std::quick_exit(1);
                }
                Frame f;
                Draw background{};
                background.tex = HD_MEN * 6;
                background.count = 6;
                background.cb.vp[0] = 4.f / 3;
                background.cb.vp[1] = background.cb.uv[0] = background.cb.uv[1] = 1;
                background.cb.comb[11] = background.cb.comb[15] = 1;
                background.sc[2] = background.sc[3] = 1;
                background.cms = background.cmt = 2;
                if (!stage.rgba.empty()) f.fresh.push_back(std::move(stage));
                f.draws.push_back(background);
                for (auto x : {-1.f, 1.f})
                    for (auto y : {1.f, -1.f})
                        f.v.push_back({x,y,0,x,y,0,(x+1)/2,(1-y)/2,255,255,255,255,0});
                f.idx = {0, 2, 3, 0, 3, 1};
                if (capture) f.swaps = 30 * step++;
                nmu::hud().append(f, f.fresh, next, true, SHAPES[1],
                                  capture ? step * 500.0 : double(SDL_GetTicks64()));
                ready_ = std::move(f);
                have_ready_ = true;
            }
        }
        SDL_Delay(8);
    }
}

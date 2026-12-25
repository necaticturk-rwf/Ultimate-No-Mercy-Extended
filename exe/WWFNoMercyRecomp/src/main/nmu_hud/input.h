#pragma once
#include "nmu_hud.h"
#include "SDL.h"

namespace nmu {
// An SDL watch observes quick taps without removing events from recompinput.
inline int SDLCALL key_event(void* window_id, SDL_Event* event) {
    if (event->type == SDL_KEYDOWN && event->key.windowID == *static_cast<Uint32*>(window_id)) {
        const auto& key = event->key.keysym;
        if (key.scancode >= SDL_SCANCODE_F1 && key.scancode <= SDL_SCANCODE_F12 &&
            !(key.mod & (KMOD_CTRL | KMOD_ALT | KMOD_SHIFT | KMOD_GUI)))
            nmu::hud().key_down(key.scancode - SDL_SCANCODE_F1 + 1, event->key.repeat != 0);
    }
    return 1;
}

inline bool start(SDL_Window* window, const std::filesystem::path& root) {
    if (hud().load(root / "assets" / "nmu_hud")) {
        static Uint32 window_id = SDL_GetWindowID(window);
        SDL_AddEventWatch(key_event, &window_id);
        return true;
    }
    return false;
}
} // namespace nmu

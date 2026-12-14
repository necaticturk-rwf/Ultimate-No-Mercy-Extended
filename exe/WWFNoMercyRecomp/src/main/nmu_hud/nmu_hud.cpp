#include "nmu_hud.h"
#include <algorithm>
#include <utility>

namespace nmu {
Hud& hud() {
    static Hud instance;
    return instance;
}

bool Hud::load(const std::filesystem::path& dir) noexcept {
    try {
        config_ = read_config(dir);
        if (!config_.enabled) return false;
        pixels_ = compose(dir, read_form(dir));
        ready_ = true;
        return true;
    } catch (...) {
        // Do not log file contents, participant names or absolute paths.
        std::fputs("[nmu] Recent Form unavailable. Check assets/nmu_hud (config, data and PNGs).\n", stderr);
        return false;
    }
}

void Hud::key_down(unsigned function_key, bool repeat) {
    if (ready_ && !repeat && function_key == config_.function_key) ++presses_;
}

void Hud::append(arcade_view::Frame& frame, std::vector<arcade_view::NewTex>& fresh,
                 int& next_texture, bool playing, float aspect, double now_ms) {
    if (!ready_) return;
    const bool toggle = (presses_.exchange(0) & 1u) != 0;
    if (!playing) {
        shown_ = false;
        return;
    }
    if (toggle) {
        shown_ = !shown_;
        opened_ = now_ms;
    }
    if (!shown_ || config_.opacity == 0) return;

    // One persistent ID outside the reader's evictable game texture cache. The
    // usual fresh list also carries the upload across a dropped frame.
    if (texture_ < 0) {
        texture_ = next_texture++;
        fresh.push_back({texture_, width, height, std::move(pixels_)});
    }

    float progress = 1;
    if (config_.animate && config_.duration_ms > 0) {
        const float t = std::clamp(float(now_ms - opened_) / config_.duration_ms, 0.f, 1.f);
        progress = 1 - (1 - t) * (1 - t) * (1 - t);
    }
    // The native backends fit the chosen picture shape to the window, then
    // multiply clip coordinates by their 4:3 correction. Undo it for this quad.
    const float w = 1080 * aspect, fit = std::min(w / 1920, 1.f);
    const float margin = config_.margin * fit;
    const float scale = std::min(config_.scale * fit, (w - 2 * margin) / width);
    const float x = width * scale / w;
    const float edge = 1 - 2 * (margin - (1 - progress) * 32 * fit) / 1080;
    const float h = 2 * height * scale / 1080;
    const float y = config_.top ? edge : h - edge;

    using namespace arcade_view;
    Draw draw{};
    draw.tex = texture_;
    draw.start = u32(frame.idx.size());
    draw.count = 6;
    draw.cms = draw.cmt = 2; // linear clamp
    draw.sc[2] = draw.sc[3] = 1;
    draw.cb.uv[0] = draw.cb.uv[1] = 1;
    draw.cb.vp[0] = std::max(1.f, aspect / (4.f / 3));
    draw.cb.vp[1] = std::max(1.f, (4.f / 3) / aspect);
    draw.cb.prim[3] = config_.opacity * progress;
    // Last combiner cycle in arcade_view_scene: RGB = texture,
    // alpha = (texture.a - zero) * primitive.a + zero.
    draw.cb.comb[11] = 1;
    draw.cb.comb[12] = 1;
    draw.cb.comb[13] = 7;
    draw.cb.comb[14] = 3;
    draw.cb.comb[15] = 7;

    const u32 base = u32(frame.v.size());
    auto vertex = [&](float px, float py, float u, float v) {
        // Matrix 0 is read_list's identity. Both interpolation endpoints match.
        frame.v.push_back({px, py, 0, px, py, 0, u, v, 255, 255, 255, 255, 0});
    };
    vertex(-x, y, 0, 0);
    vertex( x, y, 1, 0);
    vertex( x, y - h, 1, 1);
    vertex(-x, y - h, 0, 1);
    for (u32 i : {0u, 1u, 2u, 0u, 2u, 3u}) frame.idx.push_back(base + i);
    frame.draws.push_back(draw);
}
} // namespace nmu

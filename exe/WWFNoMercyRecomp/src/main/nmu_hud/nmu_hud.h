#pragma once

#include "../arcade_view_shared.h"
#include <array>
#include <filesystem>
#include <string>

namespace nmu {
constexpr unsigned width = 1600, height = 220;

struct Config {
    bool enabled = true;
    unsigned function_key = 5;
    float opacity = 1, scale = 1, margin = 54;
    bool top = false, animate = true;
    unsigned duration_ms = 250;
};

enum class Result { Empty, Win, Loss, Draw, NoContest };
struct Participant {
    std::string name;
    std::array<Result, 5> results{};
    std::string summary() const;
};
using RecentForm = std::array<Participant, 2>;

Config read_config(const std::filesystem::path& dir);
RecentForm read_form(const std::filesystem::path& dir);
std::vector<uint8_t> compose(const std::filesystem::path& dir, const RecentForm& form);

// Same condition as match_running() in mod/src/logic.c. Excludes attract demos.
inline bool in_match(int32_t mode, uint16_t frames) {
    return mode == -2 && frames != 0xffff;
}

class Hud {
public:
    // Called once, before the game starts. Unavailable panels remain inert.
    bool load(const std::filesystem::path& dir) noexcept;
    void key_down(unsigned function_key, bool repeat);
    void append(arcade_view::Frame& frame, std::vector<arcade_view::NewTex>& fresh,
                int& next_texture, bool playing, float aspect, double now_ms);
private:
    Config config_;
    bool ready_ = false;
    std::vector<uint8_t> pixels_;
    std::atomic<unsigned> presses_{0}; // SDL -> frame builder. No input polling on the GPU thread.
    int texture_ = -1;
    bool shown_ = false;
    double opened_ = 0;
};

Hud& hud();
} // namespace nmu

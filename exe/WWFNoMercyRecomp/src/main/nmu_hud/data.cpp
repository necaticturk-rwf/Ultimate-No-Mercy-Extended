#include "nmu_hud.h"
#include "json/json.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace nmu {
namespace {
using Json = nlohmann::json;

Json read_json(const std::filesystem::path& file) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    auto size = input.tellg();
    if (size <= 0 || size > 65536) throw std::runtime_error("Missing or oversized JSON");
    std::string text(size_t(size), ' ');
    input.seekg(0);
    if (!input.read(text.data(), size)) throw std::runtime_error("Short JSON read");
    return Json::parse(text, [](int depth, Json::parse_event_t, Json&) {
        if (depth > 12) throw std::runtime_error("Excessive JSON nesting");
        return true;
    });
}

std::string required(const Json& source, const char* key) {
    auto value = source.at(key).get<std::string>();
    if (value.size() > 96 || value.find_first_not_of(' ') == std::string::npos ||
        std::any_of(value.begin(), value.end(), [](unsigned char c) { return c < 32 || c == 127; }))
        throw std::runtime_error("Invalid ID or name");
    return value;
}

Result result(const Json& value) {
    if (value.is_null() || value == "") return Result::Empty;
    if (value == "W") return Result::Win;
    if (value == "L") return Result::Loss;
    if (value == "D") return Result::Draw;
    if (value == "NC") return Result::NoContest;
    throw std::runtime_error("Unknown result");
}
} // namespace

Config read_config(const std::filesystem::path& dir) {
    Config c;
    auto path = dir / "nmu_hud_config.json";
    if (!std::filesystem::exists(path)) return c;
    const auto j = read_json(path);
    c.enabled = j.value("enabled", c.enabled);
    if (!c.enabled) return c;
    const auto key = j.value("recent_form_hotkey", "F5");
    for (c.function_key = 1; c.function_key <= 12; ++c.function_key)
        if (key == "F" + std::to_string(c.function_key)) break;
    if (c.function_key > 12 || c.function_key == 2 || c.function_key == 11)
        throw std::runtime_error("Invalid or reserved key");
    const auto pos = j.value("position", "bottom_center");
    c.top = pos == "top_center";
    if (!c.top && pos != "bottom_center") throw std::runtime_error("Invalid position");
    auto number = [&](const char* field, float fallback, double low, double high) {
        if (!j.contains(field)) return fallback;
        if (!j.at(field).is_number()) throw std::runtime_error("Expected number");
        return float(std::clamp(j.at(field).get<double>(), low, high));
    };
    c.opacity = number("opacity", c.opacity, 0, 1);
    c.scale = number("scale", c.scale, .25, 2);
    c.margin = number("margin", c.margin, 0, 300);
    c.animate = j.value("animation_enabled", c.animate);
    c.duration_ms = unsigned(number("animation_duration_ms", c.duration_ms, 0, 2000));
    return c;
}

RecentForm read_form(const std::filesystem::path& dir) {
    const auto j = read_json(dir / "nmu_live_data.json");
    if (!j.at("schema_version").is_number_integer() || j.at("schema_version") != 1)
        throw std::runtime_error("Unsupported NMU schema");
    required(j, "show_id");
    required(j, "match_id");
    const auto& people = j.at("participants");
    if (!people.is_array() || people.size() != 2) throw std::runtime_error("Expected two participants");
    RecentForm form;
    for (size_t i = 0; i < form.size(); ++i) {
        const auto& p = people.at(i);
        required(p, "wrestler_id");
        form[i].name = required(p, "wrestler_name");
        const auto& history = p.at("recent_results");
        if (!history.is_array() || history.size() > 5) throw std::runtime_error("Expected up to five matches");
        std::transform(history.begin(), history.end(), form[i].results.begin(), result);
    }
    return form;
}

std::string Participant::summary() const {
    auto wins = std::count(results.begin(), results.end(), Result::Win);
    auto losses = std::count(results.begin(), results.end(), Result::Loss);
    return std::to_string(wins) + (wins == 1 ? " WIN / " : " WINS / ") +
           std::to_string(losses) + (losses == 1 ? " LOSS" : " LOSSES");
}
} // namespace nmu

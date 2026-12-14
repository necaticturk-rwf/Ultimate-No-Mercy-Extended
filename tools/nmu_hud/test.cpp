// ROM-free component checks. No game, GPU, desktop or user files required.
#include "nmu_hud/nmu_hud.h"
#include "lodepng/lodepng.h"
#include "json/json.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace nmu;
namespace fs = std::filesystem;
using json = nlohmann::json;
using arcade_view::Frame;

static int checks;
#define CHECK(expr) do { ++checks; if (!(expr)) throw std::runtime_error(#expr); } while (false)

struct Scene {
    Hud panel;
    int next = 300;
    Frame render(bool match = true, double ms = 0, float aspect = 16.f / 9) {
        Frame f;
        panel.append(f, f.fresh, next, match, aspect, ms);
        return f;
    }
};

static void test_frames(const fs::path& dir) {
    CHECK(!in_match(-6, 2) && !in_match(0, 42) && !in_match(-2, 0xffff));
    CHECK(in_match(-2, 0) && in_match(-2, 3000));
    Scene s;
    CHECK(s.panel.load(dir));
    auto press = [&] { s.panel.key_down(5, false); };
    press();
    CHECK(s.render(false).draws.empty());
    s.panel.key_down(2, false);
    s.panel.key_down(11, false);
    CHECK(s.render().draws.empty());
    press();
    auto opened = s.render();
    CHECK(opened.draws.size() == 1 && opened.draws[0].cb.prim[3] == 0);
    CHECK(opened.fresh.size() == 1 && opened.fresh[0].id == 300);
    CHECK(opened.fresh[0].rgba.size() == width * height * 4);
    for (int n = 0; n < 30; ++n) s.panel.key_down(5, true);
    auto middle = s.render(true, 125);
    CHECK(middle.draws.size() == 1 && middle.fresh.empty());
    CHECK(middle.draws[0].cb.prim[3] > 0 && middle.draws[0].cb.prim[3] < 1);
    CHECK(middle.v[0].y > opened.v[0].y);
    for (float a : {4.f/3, 16.f/9, 16.f/10, 21.f/9, 3.f/4, 9.f/16}) {
        auto f = s.render(true, 250, a);
        CHECK(f.draws.size() == 1 && f.v.size() == 4 && f.idx.size() == 6);
        auto& d = f.draws.front();
        CHECK(!d.target && !d.zmode && !d.cull && d.tex == 300 && d.cb.prim[3] == 1);
        CHECK(d.cb.comb[11] == 1 && d.cb.comb[12] == 1 && d.cb.comb[13] == 7 &&
              d.cb.comb[14] == 3 && d.cb.comb[15] == 7);
        float xs = d.cb.vp[0] * std::min(1.f, (4.f/3)/a);
        float ys = d.cb.vp[1] * std::min(1.f, a/(4.f/3));
        float x = f.v[1].x * xs, y = (f.v[0].y - f.v[2].y) * ys;
        CHECK(std::abs(2 * x * a / y - float(width)/height) < .001f);
        CHECK(x < 1 && f.v[2].y * ys > -1 && f.v[0].y * ys < 0);
        CHECK(f.v[0].xf == 0 && f.v[0].px == f.v[0].x && f.v[0].py == f.v[0].y);
        if (a == 16.f/9) {
            CHECK(std::abs(1920*x - 1600) < .01 && std::abs(540*y - 220) < .01);
            CHECK(std::abs(540*(1 + f.v[2].y) - 54) < .01);
        }
    }
    press();
    CHECK(s.render().draws.empty());
    press();
    CHECK(!s.render().draws.empty());
    CHECK(s.render(false).draws.empty() && s.render().draws.empty());
    bool stable = true;
    for (int n = 0; n < 1000; ++n) {
        press();
        auto f = s.render();
        if (f.draws.size() != size_t(1 - n % 2) || !f.fresh.empty()) stable = false;
    }
    CHECK(stable && s.next == 301);
}

static void test_files(const fs::path& dir) {
    fs::path tmp = fs::temp_directory_path() / ("nmu-test-" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(tmp));
    struct Cleanup {
        fs::path dir;
        ~Cleanup() { std::error_code ec; fs::remove_all(dir, ec); }
    } cleanup{tmp};
    auto data = tmp / "nmu_live_data.json", cfg = tmp / "nmu_hud_config.json";
    auto fails = [&] {
        Scene s;
        CHECK(!s.panel.load(tmp));
        s.panel.key_down(5, false);
        CHECK(s.render().draws.empty());
    };
    CHECK(read_config(tmp).function_key == 5);
    fails(); // missing data
    for (auto& entry : fs::directory_iterator(dir))
        if (entry.path().extension() == ".png") fs::copy_file(entry.path(), tmp / entry.path().filename());
    for (const std::string text : {"{bad", "{}", "null", "[]", "{\"schema_version\":2}"}) {
        std::ofstream(data) << text;
        fails();
    }
    std::ofstream(data) << std::string(65537, ' ');
    fails();
    auto sample = json::parse(std::ifstream(dir / data.filename()));
    for (auto field : {"wrestler_name", "wrestler_id", "recent_results"}) {
        auto broken = sample;
        broken.at("participants").at(1).erase(field);
        std::ofstream(data) << broken;
        fails();
    }
    auto& p = sample.at("participants").at(0);
    p["recent_results"] = {"W", "W", "L", "D", "NC", "L"};
    std::ofstream(data) << sample;
    fails();
    p["recent_results"] = {"??"};
    std::ofstream(data) << sample;
    fails();
    p["wrestler_name"] = std::string(90, 'X');
    p["recent_results"] = {"D", "NC", nullptr, "W"};
    std::ofstream(data) << sample;
    auto form = read_form(tmp);
    CHECK(form[0].summary() == "1 WIN / 0 LOSSES");
    CHECK(form[0].results[2] == Result::Empty && form[0].results[4] == Result::Empty);
    CHECK(form[0].results[0] == Result::Draw && form[0].results[1] == Result::NoContest);
    CHECK(compose(tmp, form) != compose(dir, read_form(dir)));
    for (auto text : {"{", "{\"enabled\":false}", "{\"recent_form_hotkey\":\"F2\"}",
                      "{\"recent_form_hotkey\":\"F11\"}", "{\"opacity\":\"invalid\"}"}) {
        std::ofstream(cfg) << text;
        fails();
    }
    std::ofstream(cfg) << R"({"recent_form_hotkey":"F7","position":"top_center","animation_enabled":false,
                             "scale":22,"margin":900,"opacity":0.6})";
    CHECK(read_config(tmp).scale == 2 && read_config(tmp).margin == 300);
    Scene s;
    CHECK(s.panel.load(tmp));
    s.panel.key_down(5, false);
    CHECK(s.render().draws.empty());
    s.panel.key_down(7, false);
    auto f = s.render();
    CHECK(f.draws.size() == 1 && f.draws.front().cb.prim[3] == .6f && f.v.front().y > 0);
    std::ofstream(tmp / "plate.png") << "bad";
    fails();
}

int main(int argc, char** argv) try {
    if (argc < 2 || argc > 3) throw std::runtime_error("usage: nmu_test <assets/nmu_hud> [panel.png]");
    const fs::path dir = argv[1];
    if (argc == 3) { // export user-edited data too, without assuming the sample
        const auto panel = compose(dir, read_form(dir));
        CHECK(lodepng::encode(argv[2], panel, width, height) == 0);
        return 0;
    }
    auto form = read_form(dir);
    CHECK(form[0].name == "KURT ANGLE" && form[0].summary() == "4 WINS / 1 LOSS");
    CHECK(form[1].name == "CHRIS JERICHO" && form[1].summary() == "3 WINS / 2 LOSSES");
    test_frames(dir);
    test_files(dir);
    std::cout << checks << " checks passed (data, composition, input and native frame commands).\n";
} catch (const std::exception& e) {
    std::cerr << "FAIL: " << e.what() << '\n';
    return 1;
}

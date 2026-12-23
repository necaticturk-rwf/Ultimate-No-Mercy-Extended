// The synthetic repair installation (repair_selftest.h). Filler bytes only: nothing here comes from a ROM.
#include "repair_selftest.h"
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../../../exe/WWFNoMercyRecomp/src/romimport/ri_core.h"
#include "../../../exe/WWFNoMercyRecomp/src/romimport/ri_json.h"

namespace importer {
namespace fs = std::filesystem;
using ri::ojson;
namespace {
constexpr const char* HULK = "Hulkamania 64 - Beta 2 Release";
std::string u8(const fs::path& p) { const auto t = p.u8string(); return std::string(t.begin(), t.end()); }

std::string filler(uint32_t seed, size_t size) {
    std::string out(size, '\0');
    uint32_t x = seed * 2654435761u + 12345u;
    for (auto& c : out) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; c = char(x & 0xFF); }
    return out;
}
std::string hex(const std::string& bytes) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    for (const unsigned char c : bytes) { out += digits[c >> 4]; out += digits[c & 15]; }
    return out;
}
void put(const fs::path& path, const std::string& bytes) {
    fs::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), std::streamsize(bytes.size()));
    if (!file) ri::fail("Test verisi yazılamadı: %s", u8(path).c_str());
}
void put_json(const fs::path& path, const ojson& value) { put(path, value.dump(2) + "\n"); }

// One Hulkamania wrestler's importer output: "old" (the earlier build) or "new" (the corrected build).
void write_output(const fs::path& dir, const std::string& id, const std::string& name, uint32_t seed, bool corrected) {
    // model: two shared files, one palette file whose name (a content hash in the real importer) changes with the fix
    put(dir / "model" / "model.json", "{\n  \"parts\": 20,\n  \"files\": [\"a\", \"b\", \"" +
        std::string(corrected ? "pal_new" : "pal_old") + "\"]\n}\n");
    put(dir / "model" / "c0.bin", filler(seed * 10 + (corrected ? 1 : 0), 2048));
    for (int c = 1; c < 4; ++c) put(dir / "model" / ("c" + std::to_string(c) + ".bin"), filler(seed * 10 + 2 + c, 1024));
    put(dir / "model" / "files" / ("shared_" + std::to_string(seed) + ".bin"), filler(seed * 10 + 7, 4096));
    put(dir / "model" / "files" / (std::string(corrected ? "palette_fixed_" : "palette_old_") + std::to_string(seed) + ".bin"),
        filler(seed * 10 + (corrected ? 9 : 8), 512));
    put(dir / "photo.bin", filler(seed * 10 + 3, 1600));
    put(dir / "photo_c1.bin", filler(seed * 10 + (corrected ? 5 : 4), 1600));
    put(dir / "photo_c2.bin", filler(seed * 10 + 6, 1600));
    put(dir / "photo_c3.bin", filler(seed * 10 + 6, 1600));
    ojson slots = ojson::array();
    for (int s = 0; s < 292; ++s) {
        const bool taunt = s >= 227 && s <= 235;
        if (taunt) slots.push_back({corrected ? 14000 + s * 3 + int(seed % 7) : 14160, 0, 0, 0});
        else slots.push_back({1000 + (s * 37 + int(seed)) % 3000, 0, 0, 0});
    }
    ojson records = ojson::object();
    records["5"] = {{"damage", 3}};
    if (corrected) records["231"] = {{"speed", 2}};
    else records["231"] = {{"speed", 1}};
    put_json(dir / "moves.json", {{"slots", slots}, {"records", records}});
    std::string moveset = filler(seed * 10 + 11, 216);
    if (corrected) moveset.replace(150, 18, filler(seed * 10 + 12, 18));
    put_json(dir / "wrestler.json", {{"id", id}, {"based_on", 1}, {"name", name}, {"short_name", name.substr(0, 8)},
        {"height", 190}, {"weight", 120}, {"music", ""}, {"model", "model"}, {"moveset", hex(moveset)},
        {"source", {{"game", HULK}, {"code", id.substr(id.size() - 4)}}}});
    put_json(dir / "conversion.json", {{"source", HULK}, {"id", id}, {"build", corrected ? "2.0" : "1.x"}});
}
} // namespace

void write_repair_fixture(const fs::path& dir) {
    if (fs::exists(dir)) ri::fail("Use a new folder for the fixture: %s", u8(dir).c_str());
    const auto game = dir / "game", fixture = dir / "fixture";
    put(game / "Ultimate No Mercy.exe", "MZ synthetic test file, not a program\n");
    ojson roster = ojson::object();
    for (int i = 1; i <= 64; ++i) roster["W" + std::to_string(i)] = 256 + i;
    put_json(game / "stories" / "_roster.json", roster);
    put(game / "stories" / "my_story.json", "{\n  \"title\": \"Kullanıcı hikâyesi\"\n}\n");
    put(game / "select_pages.json", "{\n  \"pages\": [\n    {\"title\": \"Kullanıcı sayfası\", \"wrestlers\": [\"saturday_night_0001\"]}\n  ]\n}\n");
    put(game / "saves" / "slot1.sav", filler(901, 4096));
    put(game / "config" / "controls.json", "{\"p1\": \"keyboard\"}\n");
    put(game / "arenas" / "Test Arena" / "arena.json", "{\"id\": \"test_arena\"}\n");
    // the other sources: their files must not change
    const struct { const char* folder; const char* prefix; const char* game; int count; } packs[] = {
        {"Saturday Night Remastered", "saturday_night_", "Saturday Night Remastered", 58},
        {"Monday Night Raw", "monday_night_raw_", "Monday Night Raw 1.1", 67},
        {"ECW House Party", "ecw_house_party_", "ECW House Party SK v1.2", 64}};
    int seed = 1000;
    for (const auto& p : packs)
        for (int i = 1; i <= p.count; ++i) {
            char id[64];
            std::snprintf(id, sizeof(id), "%s%04x", p.prefix, i);
            const auto folder = game / "wrestlers" / "Other" / p.folder / id;
            put_json(folder / "wrestler.json", {{"id", id}, {"name", std::string(p.folder) + " " + std::to_string(i)},
                {"moveset", hex(filler(++seed, 216))}, {"source", {{"game", p.game}}}});
            put(folder / "photo.bin", filler(seed, 1600));
        }
    // the 34 Hulkamania wrestlers: the four the user reported, then synthetic ones
    struct Hulk { std::string id, name; };
    std::vector<Hulk> hulks = {{"hulkamania64_beta2_0d14", "JUNK YARD DOG"}, {"hulkamania64_beta2_0d0e", "MR.USA TONY ATLAS"},
        {"hulkamania64_beta2_0d0f", "ROCKY JOHNSON"}, {"hulkamania64_beta2_0d13", "ADRIAN ADONIS"}};
    for (int i = 0; hulks.size() < 34; ++i) {
        char id[64];
        std::snprintf(id, sizeof(id), "hulkamania64_beta2_%04x", 0x0e00 + i);
        hulks.push_back({id, "HULK TEST " + std::to_string(i + 5)});
    }
    ojson expected = ojson::object();
    for (size_t i = 0; i < hulks.size(); ++i) {
        const auto& [id, name] = hulks[i];
        const uint32_t s = uint32_t(i + 1);
        write_output(fixture / id / "old", id, name, s, false);
        write_output(fixture / id / "new", id, name, s, true);
        const auto folder = game / "wrestlers" / "Other" / "Hulkamania 64" / id;
        fs::create_directories(folder);
        fs::copy(fixture / id / "old", folder, fs::copy_options::recursive);
        ojson e = {{"name", name}, {"case", "earlier build, untouched"}, {"repaired", true}};
        switch (i) {
        case 4: {   // the player changed taunt slot 229: kept, the other taunts update
            std::ifstream in(folder / "moves.json", std::ios::binary);
            auto moves = ojson::parse(in);
            in.close();
            moves["slots"][229] = {777, 0, 0, 0};
            put_json(folder / "moves.json", moves);
            e = {{"name", name}, {"case", "user-edited taunt slot 229"}, {"repaired", true}, {"kept_slot", 229}};
            break;
        }
        case 5:     // custom entrance media
            put(folder / "theme.mp3", filler(5001, 8192));
            put(folder / "entrance.mp4", filler(5002, 8192));
            e = {{"name", name}, {"case", "custom theme.mp3 and entrance video"}, {"repaired", true}, {"untouched", {"theme.mp3", "entrance.mp4"}}};
            break;
        case 6: {   // the player renamed him and changed his weight: the repair keeps both
            std::ifstream in(folder / "wrestler.json", std::ios::binary);
            std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            in.close();
            text.replace(text.find("\"" + name + "\""), name.size() + 2, "\"KULLANICI ADI Çğş\"");
            text.replace(text.find("\"weight\": 120"), 13, "\"weight\": 133");
            put(folder / "wrestler.json", text);
            e = {{"name", name}, {"case", "user-edited name and weight"}, {"repaired", true}, {"kept_name", "KULLANICI ADI Çğş"}};
            break;
        }
        case 7:     // an override that sets the moveset: reported, never changed
            put(folder / "wrestler.override.json", "{\n  \"moveset\": \"" + hex(filler(7007, 216)) + "\"\n}\n");
            e = {{"name", name}, {"case", "wrestler.override.json sets moveset"}, {"repaired", true}, {"override_note", true},
                 {"untouched", {"wrestler.override.json"}}};
            break;
        case 8:     // a broken moves.json: this wrestler is not repaired, nothing of his changes
            put(folder / "moves.json", "{ \"slots\": [ broken\n");
            e = {{"name", name}, {"case", "malformed moves.json"}, {"repaired", false}};
            break;
        case 9:     // moves.json deleted by the player: not recreated, the rest updates
            fs::remove(folder / "moves.json");
            e = {{"name", name}, {"case", "moves.json missing"}, {"repaired", true}, {"missing", "moves.json"}};
            break;
        case 10:    // a custom portrait for costume 2 -- here the corrected build changes photo_c1, so make it c1
            put(folder / "photo_c1.bin", filler(1010, 1600));
            e = {{"name", name}, {"case", "custom portrait photo_c1.bin"}, {"repaired", true}, {"untouched", {"photo_c1.bin"}}};
            break;
        case 11:    // a model file the player added: the model is not touched
            put(folder / "model" / "files" / "my_texture.bin", filler(1111, 256));
            e = {{"name", name}, {"case", "user-modified model folder"}, {"repaired", true}, {"model_kept", true}};
            break;
        case 12:    // already repaired
            fs::remove_all(folder);
            fs::create_directories(folder);
            fs::copy(fixture / id / "new", folder, fs::copy_options::recursive);
            e = {{"name", name}, {"case", "already repaired"}, {"repaired", false}, {"already", true}};
            break;
        default: break;
        }
        expected[id] = e;
    }
    put_json(dir / "expected.json", expected);
}

} // namespace importer

#pragma once

#include "ri_core.h"
#include "ri_json.h"
#include <algorithm>
#include <set>

namespace plates {
using namespace ri;

struct Layer {
    int index, tw, th, x, y, width, height;
    int bytes() const { return 48 + tw * th / 2; }
};

struct Show {
    int venue, arena, bank;
    const char *id, *title, *digest;
    std::vector<Layer> layers;
};

// ROM 0x755F4 + venue * 52, +2 picture bank, +16 pointer to the entrance list.
// Coordinates are in the original 320-wide system, relative to (160, 200).
inline const Show shows[] = {
    {0,10,0x3f,"revenge_nitro","Monday Nitro",
     "d7984dafab3621cd7818b71bbb9b670dad14002c580cad1c7020e380ff6c8014",
     {{18,64,64,-110,-24,40,40},{19,256,16,-70,-24,140,8},{20,128,32,-70,-16,140,32}}},
    {4,11,0x47,"revenge_halloween_havoc","Halloween Havoc",
     "807ee748c7f914179c90349ac003f2b67bda8d24105011b9a824c122aebf58a5",
     {{22,64,64,-94,24,48,48}}},
    {3,12,0x3d,"revenge_bash_at_the_beach","Bash at the Beach",
     "1e09aade93755039eba72a7dc3fac5ec92ead84a106de2cd1adab49a7d81e142",
     {{48,16,64,-86,-44,16,64},{48,16,64,70,-44,16,64}}},
    {1,14,0x43,"revenge_souled_out","Souled Out",
     "4378c8fb05aade4cdd71d8a27753995eb4ff29291241ed43b8204b677bbb3e40",
     {{22,128,32,-102,-16,172,32},{23,64,64,-102,-16,32,32}}},
    {2,15,0x45,"revenge_superbrawl","SuperBrawl",
     "8b5b8032ddb49d3aca826b9bfa951cd7c39411a8bb6d0f0b656358bacd868095",
     {{10,128,32,-70,-16,140,32}}},
    {5,16,0x41,"revenge_starrcade","Starrcade",
     "2725f9fffee8ea15a7f8ee23fd6240f4b920adc3a313e5935a685ec48128287b",
     {{24,16,16,-160,-24,320,48},{24,64,64,-118,-24,48,48}}}
};

inline const Show* by_id(const std::string& id) {
    for (const auto& s : shows) if (id == s.id) return &s;
    return nullptr;
}

inline ojson metadata(const Show& s) {
    ojson layers = ojson::array();
    for (auto& l : s.layers)
        layers.push_back({{"index",l.index},{"tile",{l.tw,l.th}},{"rect",{l.x,l.y,l.width,l.height}}});
    return {{"schema",1},{"id",s.id},{"source","revenge"},{"venue",s.venue},{"bank",s.bank},
            {"format","aki-tex-ci4-rgba5551"},{"layers",layers},{"sha256",s.digest},
            {"text_center",{240,202}},{"animation",s.id}};
}

inline Bytes bounded(const fs::path& path, size_t limit) {
    Bytes b;
    if (!read_file_if(path,b,limit)) fail("Dosya eksik veya boyutu geçersiz.");
    return b;
}

inline ojson json_file(const fs::path& path) {
    auto bytes = bounded(path, 65536);
    std::vector<std::set<std::string>> keys;
    return ojson::parse(std::string(bytes.begin(),bytes.end()), [&](int depth, ojson::parse_event_t event, ojson& value) {
        using Event = ojson::parse_event_t;
        if (event == Event::object_start) keys.emplace_back();
        if (event == Event::key && !keys.back().insert(value.get<std::string>()).second)
            fail("Yinelenen alan.");
        if (event == Event::object_end) keys.pop_back();
        if (depth > 12) fail("Geçersiz yapı.");
        return true;
    });
}

inline Bytes load(const fs::path& root, const Show& s) {
    auto dir = root / "nameplates" / s.id;
    auto bytes = bounded(dir / "layers.tex", 6288);
    if (sha256_hex(bytes) != s.digest || json_file(dir/"nameplate.json") != metadata(s))
        fail("İsimlik doğrulanamadı.");
    return bytes;
}

inline const Show* resolve(const fs::path& root, int arena) {
    if (arena < 0 || arena >= 23) return nullptr;
    auto dir = root/"nameplates"/"assignments"/std::to_string(arena);
    fs::path p;
    if (fs::exists(dir)) {
        for(auto& entry : fs::directory_iterator(dir)) {
            auto name=entry.path().stem().string();
            if(entry.path().extension()==".json" && name.size()==8 &&
               name.find_first_not_of("0123456789")==std::string::npos && entry.path()>p)
                p=entry.path();
        }
    }
    if (!p.empty()) {
        auto j = json_file(p);
        if (j.size()!=3 || j.at("schema")!=1 || j.at("arena")!=arena) return nullptr;
        return by_id(j.at("nameplate").get<std::string>());
    }
    for (const auto& s : shows) if (s.arena==arena) return &s;
    return nullptr;
}
} // namespace plates

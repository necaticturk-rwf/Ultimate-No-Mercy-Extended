// ri_wmroster.cpp (phase3 p3folders, 2026-11-19): WrestleMania 2000's roster records -- see ri_wmroster.h.
#include "ri_wmroster.h"
#include <algorithm>

namespace ri {

static constexpr uint32_t MAIN_VRAM = 0x80000400, MAIN_ROM = 0x1000, MAIN_END = 0x144AA0;   // (wm2000\game.py)
static constexpr uint32_t ROSTER = 0x800411B0, ROSTER_N = 0x4C;

Bytes wm_main_ram(const Bytes& rom) {
    if (rom.size() < MAIN_END) fail("wm_main_ram: the ROM is too short");
    Bytes img(0x800000);
    std::memcpy(img.data() + (MAIN_VRAM & 0x7FFFFF), rom.data() + MAIN_ROM, MAIN_END - MAIN_ROM);
    return img;
}

std::vector<WmRecord> wm_roster(const Bytes& ram) {
    return wm_roster([&](uint32_t addr) {
        size_t at = addr & 0x7FFFFF;
        return at < ram.size() ? std::span<const uint8_t>(ram).subspan(at) : std::span<const uint8_t>();
    }, ram.size());
}

std::vector<WmRecord> wm_roster(const WmAddressView& view, size_t name_limit) {
    auto read = [&](uint32_t addr, size_t size) {
        auto data = view(addr);
        if (data.size() < size) fail("WM-format roster: %zu bytes at 0x%08X are outside the mapped data", size, addr);
        return data.first(size);
    };
    const auto table = read(ROSTER, 4 * ROSTER_N);
    std::vector<WmRecord> out;
    for (uint32_t k = 0; k < ROSTER_N; k++) {
        const auto rec = read(be32(table.data() + 4 * k), 0x24);
        WmRecord e;
        e.k = (int)k;
        const auto name_view = view(be32(rec.data()));
        if (name_view.empty()) fail("WM-format roster: slot %u has an unmapped name pointer", k);
        const auto name = name_view.first(std::min(name_limit, name_view.size()));
        const auto end = std::find(name.begin(), name.end(), 0);
        if (end == name.end()) fail("WM-format roster: slot %u has an unterminated name", k);
        e.raw_name.assign(name.begin(), end);
        e.id = be16(rec.data() + 4); e.ord = be16(rec.data() + 6);
        e.height = be16(rec.data() + 8); e.weight = be16(rec.data() + 10);
        e.moves = be16(rec.data() + 12); e.abilities = be16(rec.data() + 14);
        e.music = rec[16]; e.video = rec[17];
        for (int i = 0; i < 4; i++) {
            const auto look = read(be32(rec.data() + 0x14 + 4 * i), 0x24);
            e.looks[i].assign(look.begin(), look.end());
        }
        out.push_back(std::move(e));
    }
    return out;
}

// Python's str.strip() for the latin-1 text these names are (whitespace: ASCII's, 0x1C-0x1F, 0x85, 0xA0)
static std::string pystrip(const std::string& s) {
    auto ws = [](unsigned char c) { return c == ' ' || (c >= 9 && c <= 13) || (c >= 0x1C && c <= 0x1F) || c == 0x85 || c == 0xA0; };
    size_t a = 0, b = s.size();
    while (a < b && ws((unsigned char)s[a])) a++;
    while (b > a && ws((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

void wm_names(const std::string& raw, std::string& full, std::string& short_name) {
    // full: re.sub(r"\{[^}]*\}", "", raw) with the angle brackets dropped
    std::string f;
    for (size_t i = 0; i < raw.size();) {
        size_t j;
        if (raw[i] == '{' && (j = raw.find('}', i + 1)) != std::string::npos) { i = j + 1; continue; }
        if (raw[i] != '<' && raw[i] != '>') f += raw[i];
        i++;
    }
    full = pystrip(f);
    // short: re.findall(r"\{([^}]*)\}|<([^>]*)>", raw) joined (the first alternative tried first at each place)
    std::string s;
    for (size_t i = 0; i < raw.size();) {
        size_t j;
        if (raw[i] == '{' && (j = raw.find('}', i + 1)) != std::string::npos) { s += raw.substr(i + 1, j - i - 1); i = j + 1; continue; }
        if (raw[i] == '<' && (j = raw.find('>', i + 1)) != std::string::npos) { s += raw.substr(i + 1, j - i - 1); i = j + 1; continue; }
        i++;
    }
    short_name = pystrip(s);
    if (short_name.empty()) short_name = full;
}

}  // namespace ri

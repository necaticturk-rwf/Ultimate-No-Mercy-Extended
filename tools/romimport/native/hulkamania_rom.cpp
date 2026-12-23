// Hulkamania 64 - Beta 2 Release: versioned source profile. Every constant below was read from the exact ROM
// (SHA-256 5b6eeb41...f720); see importer-research/hulkamania-beta2/ROM_ANALYSIS.md.
#include "hulkamania_rom.h"
#include "ri_mips.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <set>

namespace ri {
namespace {
constexpr size_t ROM_SIZE = 0x4000000;
constexpr size_t FILE_LIMIT = 0x400000;

// Main segment: identical layout to WrestleMania 2000 (USA).
constexpr uint32_t MAIN_RAM = 0x80000400, MAIN_ROM = 0x1000, MAIN_SIZE = 0x4B0C0;
// Names and looks of the roster: ROM 0x1F00000 copied to 0x80402000 (0x2456 words) by the routine at ROM 0x1FD0138.
constexpr uint32_t ROSTER_RAM = 0x80402000, ROSTER_ROM = 0x1F00000, ROSTER_SIZE = 0x9158;
// The same routine then points runtime roster entries 0x4C..0xD8 at 0x80402004 + 0x40 * i: the expansion records
// (a WrestleMania 2000 record of 0x24 bytes followed by its default label). Every select and match routine walks the
// runtime table at 0x80400000 with 0xD9 entries (slti ...,0xD9 at RAM 0x80009F28, 0x8000AC58 and 13 more places).
constexpr uint32_t RUNTIME_ROSTER = 0x80400000, RUNTIME_COUNT = 0xD9, BASE_COUNT = 0x4C;
constexpr uint32_t EXPANSION_RAM = 0x80402004, EXPANSION_STRIDE = 0x40;
constexpr uint32_t STATIC_ROSTER = 0x800411B0;
constexpr uint32_t EXPANSION_FLAG = 0x8004A050;   // set to 1 by the boot routine at main 0x8004A190
// Arena names: the pointer table at 0x80422260 resolves into the hack's data block and, for the five WrestleMania 2000
// venue names, into the select overlay (ROM 0x4C180 at 0x800E1BB0). The data-block window keeps the delta of the
// verified 0x80420000 <- ROM 0x1F10000 copy (EXPANSION_COPIES), which reaches back to 0x80410000 <- ROM 0x1F00000.
constexpr uint32_t ARENA_DATA_RAM = 0x80410000, ARENA_DATA_ROM = 0x1F00000, ARENA_DATA_SIZE = 0x13000;
constexpr uint32_t SELECT_RAM = 0x800E1BB0, SELECT_ROM = 0x4C180, SELECT_SIZE = 0x27210;
constexpr uint32_t ARENA_NAMES = 0x80422260;
constexpr int ARENA_COUNT = 16;

// The hack's file loader (RAM 0x80003CE8 = ROM 0x48E8): lui a0,0x03FA / addiu a0,a0,0 and the init loop bound.
constexpr uint32_t TABLE = 0x03FA0000, BASE = 0x144AA0, ENTRIES = 0x4689;   // files 1 .. 0x4688
constexpr uint32_t RELOC_A = 0x03F60000, RELOC_A_FIRST = 0x1DF3, RELOC_A_LAST = 0x281B;
constexpr uint32_t RELOC_B = 0x036B00E0, RELOC_B_FIRST = 0x2831, RELOC_B_LAST = 0x2833;
constexpr uint32_t OVERRIDE_FIRST = 0x43D4, OVERRIDE_LAST = 0x43F4;           // j 0x8046C500 (not reconstructed)

struct Copy { uint32_t ram, rom, size; };
// Expansion Pak memory the hack fills from the cartridge with word-copy loops. Each source, destination and length is
// the immediate operands of the copy loop named in the comment (RAM address of the loop, or ROM address of loader code).
constexpr Copy EXPANSION_COPIES[] = {
    { ROSTER_RAM, ROSTER_ROM, ROSTER_SIZE },   // roster block, loader 0x8043E2B8
    { 0x8040B200, 0x01FB8000, 0x03D0 },        // loader 0x8043E6BC
    { 0x8040C000, 0x02010000, 0x4000 },        // boot stage, main 0x8004A3C0
    { 0x80410000, 0x0004EE80, 0x3520 },        // main 0x80020844: DMA (jal 0x80000660) during game init
    { 0x80416800, 0x01F09158, 0x5F10 },        // loader 0x8043ECBC (0x17C4 words)
    { 0x8041E280, 0x0325B940, 0x152C },        // loader 0x8043EC50: select and move hook bodies
    { 0x80420000, 0x01F10000, 0xA000 },        // loader 0x8043E614 (0x2800 words)
    { 0x8042A000, 0x020A8A90, 0x0800 },        // copy loop at ROM 0x1F123C4 (0x200 words)
    { 0x8043E000, 0x01F04EAC, 0x0180 },        // copy loop at ROM 0x1F05200 (0x60 words)
    { 0x8043E180, 0x01FD0000, 0x0C90 },        // hook library (loader), main 0x800335D0
    { 0x8045E000, 0x01FC0000, 0xEA40 },        // main 0x8004A1AC
    { 0x8046D000, 0x01FC8D20, 0x0940 },        // copy loop at ROM 0x1FCE4A4 (0x250 words)
    { 0x80520000, 0x02014000, 0x0B00 },        // boot stage 0x8040CF70
    { 0x80614000, 0x0016E000, 0x0A00 },        // boot stage
    { 0x80614A00, 0x0034DB00, 0x0500 },        // boot stage 0x8040FF34 (0x140 words, copy loop 0x8040CF84)
};

struct Expected { uint32_t rom; uint32_t word; const char* what; };
constexpr Expected LOADER[] = {
    { 0x48E8, 0x3C0403FA, "file table (lui a0,0x03FA)" },
    { 0x48EC, 0x24840000, "file table (addiu a0,a0,0)" },
    { 0x499C, 0x2E424688, "file count (sltiu v0,s2,0x4688)" },
};

std::span<const uint8_t> window(std::span<const uint8_t> rom, uint32_t address, uint32_t ram, uint32_t base, uint32_t size) {
    const uint32_t offset = address - ram;
    if (address < ram || offset >= size) return {};
    return rom.subspan(base + offset, size - offset);
}

bool same_look(const Bytes& a, const Bytes& b) { return a == b; }
}  // namespace

const char* hulkamania_route_name(HulkamaniaRoute route) {
    switch (route) {
    case HulkamaniaRoute::table: return "table";
    case HulkamaniaRoute::relocation_a: return "relocation_a";
    case HulkamaniaRoute::relocation_b: return "relocation_b";
    case HulkamaniaRoute::runtime_override: return "runtime_override";
    default: return "invalid";
    }
}

const char* hulkamania_slot_name(HulkamaniaSlot kind) {
    switch (kind) {
    case HulkamaniaSlot::base: return "base";
    case HulkamaniaSlot::expansion_named: return "expansion";
    case HulkamaniaSlot::expansion_placeholder: return "expansion_placeholder";
    default: return "expansion_unresolved";
    }
}

const char* hulkamania_role_name(WmHackRole role) {
    switch (role) {
    case WmHackRole::wrestler: return "wrestler";
    case WmHackRole::woman: return "woman";
    case WmHackRole::manager: return "manager";
    case WmHackRole::valet: return "valet";
    case WmHackRole::edit: return "edit";
    default: return "dummy";
    }
}

HulkamaniaBeta2Rom::HulkamaniaBeta2Rom(std::span<const uint8_t> rom) : rom_(rom) {
    if (rom.size() != ROM_SIZE || be32(rom.data()) != 0x80371240)
        fail("Hulkamania 64 Beta 2: unexpected ROM size or byte order");
    if (std::memcmp(rom.data() + 0x20, "HULKAMANIA 64 BETA 2", 20) != 0)
        fail("Hulkamania 64 Beta 2: unexpected internal name");
    for (const auto& e : LOADER)
        if (be32(rom.data() + e.rom) != e.word) fail("Hulkamania 64 Beta 2: unexpected %s", e.what);

    table_.resize(ENTRIES);
    for (uint32_t i = 0; i < ENTRIES; ++i) table_[i] = be32(rom.data() + TABLE + 4 * i);
    if ((table_[0] & ~1u) != 0) fail("Hulkamania 64 Beta 2: the file table does not start at the data base");

    records_ = wm_roster([&](uint32_t address) {
        if (auto v = window(rom_, address, MAIN_RAM, MAIN_ROM, MAIN_SIZE); !v.empty()) return v;
        return window(rom_, address, ROSTER_RAM, ROSTER_ROM, ROSTER_SIZE);
    }, 64);
    if (records_.size() != BASE_COUNT) fail("Hulkamania 64 Beta 2: unexpected roster size");
    kinds_.assign(BASE_COUNT, HulkamaniaSlot::base);
    read_expansion();

    std::set<int> ids;
    for (const auto& record : records_)
        if (record.ord != record.k || !ids.insert(record.id).second)
            fail("Hulkamania 64 Beta 2: invalid roster identity at slot %d", record.k);
    // A moveset shared by two named records belongs to managers (Jimmy Hart and Bobby Heenan use file 978).
    std::map<int, int> moves_users;
    for (const auto& record : records_)
        if (named(record) && record.moves) ++moves_users[record.moves];
    for (const auto& [moves, users] : moves_users)
        if (users > 1) shared_moves_.insert(moves);

    size_t base_named = 0, expansion_named = 0;
    for (const auto& record : records_) {
        if (!installable(role(record))) continue;
        if (record.raw_name.empty() || !record.moves || !record.abilities)
            fail("Hulkamania 64 Beta 2: roster slot %d has no moveset", record.k);
        if (file_problem(record.moves) || file_problem(record.abilities) ||
            file(record.moves).size() != 200 || file(record.abilities).size() != 30)
            fail("Hulkamania 64 Beta 2: roster slot %d has an unexpected moveset", record.k);
        ++(record.k < (int)BASE_COUNT ? base_named : expansion_named);
    }
    if (base_named != 58 || expansion_named != 24)
        fail("Hulkamania 64 Beta 2: unexpected count of named roster entries (%zu + %zu)", base_named, expansion_named);
    arenas_ = read_arenas();
}

HulkamaniaRoute HulkamaniaBeta2Rom::route(uint32_t id) const {
    if (id == 0 || id >= 0x49BE) return HulkamaniaRoute::invalid;     // the load routine rejects 0x49BE and above
    if (id >= RELOC_A_FIRST && id <= RELOC_A_LAST) return HulkamaniaRoute::relocation_a;
    if (id >= RELOC_B_FIRST && id <= RELOC_B_LAST) return HulkamaniaRoute::relocation_b;
    if (id >= OVERRIDE_FIRST && id <= OVERRIDE_LAST) return HulkamaniaRoute::runtime_override;
    if (id >= ENTRIES) return HulkamaniaRoute::runtime_override;       // j 0x80463DC0: Expansion Pak handler
    return HulkamaniaRoute::table;
}

std::optional<std::string> HulkamaniaBeta2Rom::file_problem(uint32_t id) const {
    switch (route(id)) {
    case HulkamaniaRoute::invalid: return strf("file %u is outside the loader's range", id);
    case HulkamaniaRoute::runtime_override:
        if (!runtime_descriptor(id)) return strf("the hack's route code gives no valid ROM location for file %u", id);
        return std::nullopt;
    case HulkamaniaRoute::relocation_a:
    case HulkamaniaRoute::relocation_b: {
        const bool a = route(id) == HulkamaniaRoute::relocation_a;
        const uint32_t at = a ? RELOC_A + 8 * (id - RELOC_A_FIRST) : RELOC_B + 8 * (id - RELOC_B_FIRST);
        const uint32_t offset = be32(rom_.data() + at), size = be32(rom_.data() + at + 4);
        if (size == 0 || size > FILE_LIMIT || offset >= rom_.size() || size > rom_.size() - offset)
            return strf("relocated file %u points outside the ROM", id);
        return std::nullopt;
    }
    default: break;
    }
    const uint32_t start = table_[id - 1] & ~1u, end = table_[id] & ~1u;
    if (end < start) return strf("file %u has a non-monotonic table entry (relocated run not resolved)", id);
    if (end - start > FILE_LIMIT) return strf("file %u exceeds the size limit", id);
    if (end > rom_.size() - BASE) return strf("file %u points outside the ROM", id);
    return std::nullopt;
}

Bytes HulkamaniaBeta2Rom::file(uint32_t id) const {
    if (auto problem = file_problem(id)) fail("Hulkamania 64 Beta 2: %s", problem->c_str());
    const auto r = route(id);
    if (r == HulkamaniaRoute::relocation_a || r == HulkamaniaRoute::relocation_b) {
        const uint32_t at = r == HulkamaniaRoute::relocation_a ? RELOC_A + 8 * (id - RELOC_A_FIRST) : RELOC_B + 8 * (id - RELOC_B_FIRST);
        const auto data = rom_.subspan(be32(rom_.data() + at), be32(rom_.data() + at + 4));
        return Bytes(data.begin(), data.end());
    }
    if (r == HulkamaniaRoute::runtime_override) {
        const auto d = *runtime_descriptor(id);
        if (!d[3]) return Bytes(rom_.begin() + d[0], rom_.begin() + d[0] + d[2]);
        return aki_lzss(rom_.data() + d[0], d[3], d[2], true);
    }
    const uint32_t start = table_[id - 1], end = table_[id] & ~1u;
    const auto data = rom_.subspan(BASE + (start & ~1u), end - (start & ~1u));
    if (!(start & 1)) return Bytes(data.begin(), data.end());
    if (data.size() < 4) fail("Hulkamania 64 Beta 2: packed file %u is truncated", id);
    const uint32_t size = be32(data.data());
    if (size == 0 || size >= FILE_LIMIT) fail("Hulkamania 64 Beta 2: invalid decoded size for file %u", id);
    // The loader reads min(next - start, 2 * size + 8) packed bytes (RAM 0x80003E68).
    const size_t packed = std::min<size_t>(data.size(), 2 * (size_t)size + 8);
    return aki_lzss(data.data(), packed, size, true);
}

std::optional<std::array<uint32_t, 4>> HulkamaniaBeta2Rom::runtime_descriptor(uint32_t id) const {
    if (auto it = runtime_files_.find(id); it != runtime_files_.end()) return it->second;
    // Runs the hack's file-info routine on the reconstructed RAM image, reading the cartridge directly as the hack
    // does. The result is used only if it describes bytes inside the ROM within the loader's own limits.
    constexpr uint32_t DESCRIPTOR = 0x807F0000;
    std::optional<std::array<uint32_t, 4>> out;
    try {
        if (!route_emu_) {
            route_emu_ = std::make_shared<Emu>(ram_image(), true);
            route_emu_->map_cartridge_words(0xB0000000, rom_);
            // The route for IDs 0x483E.. reads its 16-byte descriptor with the game's PI DMA routine
            // (0x80000660: a0 = ROM offset, a1 = RAM, a2 = length); serve it from the ROM with bounds checks.
            route_emu_->hooks[0x80000660] = [this](Emu& e) {
                const uint32_t from = e.r[4], to = e.r[5], n = e.r[6];
                if (n > 0x1000 || from > rom_.size() || n > rom_.size() - from) fail("Hulkamania 64 Beta 2: DMA outside the ROM");
                e.wbytes(to, rom_.data() + from, n);
                return true;
            };
        }
        Emu& e = *route_emu_;
        e.wbytes(DESCRIPTOR, Bytes(16));
        e.call(0x80003DD4, { DESCRIPTOR, id }, {}, 0x807FF000, 20'000);
        std::array<uint32_t, 4> d{};
        for (int k = 0; k < 4; ++k) d[k] = e.r32(DESCRIPTOR + 4 * k);
        const bool inside = d[0] < d[1] && d[1] <= rom_.size() && d[2] > 0 && d[2] <= FILE_LIMIT;
        const bool fits = d[3] ? d[3] <= d[1] - d[0] : d[2] <= d[1] - d[0];
        if (inside && fits) out = d;
    } catch (const Error&) {
    }
    runtime_files_[id] = out;
    return out;
}

Bytes HulkamaniaBeta2Rom::ram_image() const {
    Bytes ram(Emu::SIZE);
    for (uint32_t a = 0x400000; a < Emu::SIZE; a += 4) put_be32(ram.data() + a, 0x0000000D);   // MIPS break
    std::memcpy(ram.data() + Emu::ix(MAIN_RAM), rom_.data() + MAIN_ROM, MAIN_SIZE);
    for (const auto& c : EXPANSION_COPIES) std::memcpy(ram.data() + Emu::ix(c.ram), rom_.data() + c.rom, c.size);
    // Runtime roster table: the expansion half is written by the traced loop; the first 0x4C entries are the static
    // table's records, in the order their ordinals (0 .. 0x4B, then 0x4C .. 0xD8 for the expansion) give.
    for (uint32_t k = 0; k < RUNTIME_COUNT; ++k) {
        const uint32_t record = k < BASE_COUNT ? be32(rom_.data() + MAIN_ROM + (STATIC_ROSTER - MAIN_RAM) + 4 * k)
                                               : EXPANSION_RAM + EXPANSION_STRIDE * (k - BASE_COUNT);
        put_be32(ram.data() + Emu::ix(RUNTIME_ROSTER + 4 * k), record);
    }
    // The boot routine that copies the 0x8045E000 block (main 0x8004A190) ends with addiu t1,zero,1 / sw t1,-0x5FB0(t0)
    // (0x8004A1F4..0x8004A1FC). Every costume packer and unpacker hook tests this word (lw t9,-0x5FB0(t9) at 0x80049FA4,
    // 0x8004A094, 0x8004A0B8 and 0x8004A224). With it clear, the select packer still spreads skin, hair and face fields
    // into the hack's base-7 code (0x8043ED68) but the match unpacker skips the decoder at 0x8045EE00, so every
    // wrestler is captured with skin = code & 7 (clamped to 0, the lightest ramp) and scrambled hair and face fields.
    if (!legacy_image_) put_be32(ram.data() + Emu::ix(EXPANSION_FLAG), 1);
    return ram;
}

bool HulkamaniaBeta2Rom::named(const WmRecord& record) const {
    const auto kind = slot_kind(record);
    if (kind == HulkamaniaSlot::expansion_named) return true;
    return kind == HulkamaniaSlot::base && record.id != 0 && record.id != 0x0A09 && !(record.id >= 0x0C01 && record.id <= 0x0C10);
}

HulkamaniaSlot HulkamaniaBeta2Rom::slot_kind(const WmRecord& record) const {
    return record.k >= 0 && record.k < (int)kinds_.size() ? kinds_[record.k] : HulkamaniaSlot::expansion_unresolved;
}

void HulkamaniaBeta2Rom::read_expansion() {
    const auto mapped_name = [&](uint32_t address) { return window(rom_, address, ROSTER_RAM, ROSTER_ROM, ROSTER_SIZE); };
    for (uint32_t i = 0; i < RUNTIME_COUNT - BASE_COUNT; ++i) {
        const uint8_t* r = rom_.data() + ROSTER_ROM + (EXPANSION_RAM - ROSTER_RAM) + EXPANSION_STRIDE * i;
        WmRecord e;
        e.k = int(BASE_COUNT + i);
        e.id = be16(r + 4); e.ord = be16(r + 6); e.height = be16(r + 8); e.weight = be16(r + 10);
        e.moves = be16(r + 12); e.abilities = be16(r + 14); e.music = r[16]; e.video = r[17];
        // The record's own label (28 bytes after it) is kept for reports when its name pointer is not resolvable.
        std::string fallback;
        for (int b = 0; b < 0x1C && r[0x24 + b]; ++b)
            if (r[0x24 + b] >= 0x20 && r[0x24 + b] <= 0x7E) fallback += char(r[0x24 + b]);
        if (fallback.size() < 3 || fallback.find_first_not_of(' ') == std::string::npos)
            fallback = strf("EXPANSION SLOT %u", i + 1);
        bool resolved = true;
        const auto name = mapped_name(be32(r));
        std::string text;
        if (name.empty()) resolved = false;
        else {
            const auto limited = name.first(std::min<size_t>(name.size(), 64));
            const auto end = std::find(limited.begin(), limited.end(), 0);
            text.assign(limited.begin(), end);
            if (end == limited.end() || text.empty()) resolved = false;
            for (unsigned char c : text) if (c < 0x20 || c > 0x7E) resolved = false;
        }
        for (int c = 0; c < 4; ++c) {
            const auto look = mapped_name(be32(r + 0x14 + 4 * c));
            if (look.size() < 0x24) { resolved = false; e.looks[c].assign(0x24, 0); }
            else e.looks[c].assign(look.begin(), look.begin() + 0x24);
        }
        HulkamaniaSlot kind;
        if (e.height == 36 && e.weight == 500) kind = HulkamaniaSlot::expansion_placeholder;   // the template's values
        else if (resolved) kind = HulkamaniaSlot::expansion_named;
        else kind = HulkamaniaSlot::expansion_unresolved;
        e.raw_name = kind == HulkamaniaSlot::expansion_named ? text : fallback;
        kinds_.push_back(kind);
        records_.push_back(std::move(e));
    }
}

WmHackRole HulkamaniaBeta2Rom::role(const WmRecord& record) const {
    switch (slot_kind(record)) {
    case HulkamaniaSlot::expansion_placeholder: return WmHackRole::edit;
    case HulkamaniaSlot::expansion_unresolved: return WmHackRole::dummy;
    default: break;
    }
    if (record.id == 0 || record.id == 0x0A09) return WmHackRole::dummy;     // empty slot 0 and "<DUMMY>"
    if (record.id >= 0x0C01 && record.id <= 0x0C10) return WmHackRole::edit;  // "<ORIGINAL n>" edit placeholders
    if (record.looks[0][0] == 7) return WmHackRole::woman;
    if (record.moves && shared_moves_.count(record.moves)) return WmHackRole::manager;   // Jimmy Hart, Bobby Heenan
    return WmHackRole::wrestler;
}

std::string HulkamaniaBeta2Rom::id(const WmRecord& record) const {
    return strf("%s_%04x", game(), record.id);
}

std::string HulkamaniaBeta2Rom::arena_id(const HulkamaniaArena& arena) const {
    return strf("%s_arena_%02d", game(), arena.slot);
}

int HulkamaniaBeta2Rom::distinct_attires(const WmRecord& record) const {
    int n = 0;
    for (int i = 0; i < 4; ++i) {
        bool seen = false;
        for (int j = 0; j < i && !seen; ++j) seen = same_look(record.looks[i], record.looks[j]);
        if (!seen) ++n;
    }
    return n;
}

std::span<const uint8_t> HulkamaniaBeta2Rom::mapped(uint32_t address) const {
    if (auto v = window(rom_, address, MAIN_RAM, MAIN_ROM, MAIN_SIZE); !v.empty()) return v;
    if (auto v = window(rom_, address, SELECT_RAM, SELECT_ROM, SELECT_SIZE); !v.empty()) return v;
    return window(rom_, address, ARENA_DATA_RAM, ARENA_DATA_ROM, ARENA_DATA_SIZE);
}

std::vector<HulkamaniaArena> HulkamaniaBeta2Rom::read_arenas() const {
    const auto table = mapped(ARENA_NAMES);
    if (table.size() < 4 * (ARENA_COUNT + 1)) fail("Hulkamania 64 Beta 2: arena name table is outside the mapped data");
    std::vector<HulkamaniaArena> out;
    for (int k = 0; k < ARENA_COUNT; ++k) {
        HulkamaniaArena a;
        a.slot = k;
        a.name_address = be32(table.data() + 4 * k);
        const auto text = mapped(a.name_address);
        const auto limited = text.first(std::min<size_t>(text.size(), 40));
        const auto end = std::find(limited.begin(), limited.end(), 0);
        if (text.empty() || end == limited.end() || end == limited.begin())
            fail("Hulkamania 64 Beta 2: arena %d has no readable name", k);
        a.name.assign(limited.begin(), end);
        for (unsigned char c : a.name)
            if (c < 0x20 || c > 0x7E) fail("Hulkamania 64 Beta 2: arena %d has an unexpected name", k);
        a.wm_venue_table = k >= 2 && k <= 6;
        a.components = {
            { "name_table", strf("0x%08X", ARENA_NAMES + 4 * k) },
            { "name_address", strf("0x%08X", a.name_address) },
            { "venue_data", a.wm_venue_table ? "wrestlemania_2000_static_venue_table" : "expansion_pak_runtime_data" },
            { "geometry", "not_resolved" }, { "textures", "not_resolved" }, { "collision", "not_resolved" },
            { "camera", "not_resolved" }, { "entrance_stage", "not_resolved" },
        };
        out.push_back(std::move(a));
    }
    // The table ends after 16 entries: the next word is text, not a pointer.
    if (!mapped(be32(table.data() + 4 * ARENA_COUNT)).empty())
        fail("Hulkamania 64 Beta 2: the arena name table is longer than expected");
    return out;
}

ojson HulkamaniaBeta2Rom::profile() const {
    size_t routes[5] = {}, unresolved = 0;
    for (uint32_t id = 1; id < 0x49BE; ++id) {
        ++routes[(int)route(id)];
        if (file_problem(id)) ++unresolved;
    }
    return {
        { "game", game() }, { "title", title() }, { "size", rom_.size() },
        { "sha1", sha1_hex(rom_.data(), rom_.size()) }, { "sha256", sha256_hex(rom_.data(), rom_.size()) },
        { "internal_name", "HULKAMANIA 64 BETA 2" }, { "base_game", "WWF WrestleMania 2000 (USA)" },
        { "file_table", strf("0x%08X", TABLE) }, { "data_base", strf("0x%06X", BASE) }, { "table_files", ENTRIES - 1 },
        { "routes", { { "table", routes[0] }, { "relocation_a", routes[1] }, { "relocation_b", routes[2] },
                      { "runtime_override", routes[3] } } },
        { "unresolved_files", unresolved },
        { "roster_records", records_.size() }, { "static_records", BASE_COUNT },
        { "expansion_records", RUNTIME_COUNT - BASE_COUNT }, { "arenas", arenas_.size() },
        { "model_conversion", "blocked: the source select and match loaders call Expansion Pak code that is not reconstructed" },
    };
}

ojson HulkamaniaBeta2Rom::wrestler_catalog_entry(const WmRecord& record) const {
    std::string full, short_name;
    wm_names(record.raw_name, full, short_name);
    ojson looks = ojson::array();
    for (int i = 0; i < 4; ++i) looks.push_back(strf("%08X", be32(record.looks[i].data())));
    return {
        { "id", id(record) }, { "slot", record.k }, { "source_id", strf("0x%04X", record.id) },
        { "name", full }, { "short_name", short_name }, { "role", hulkamania_role_name(role(record)) },
        { "slot_kind", hulkamania_slot_name(slot_kind(record)) },
        { "height", record.height }, { "weight", record.weight }, { "moves_file", record.moves },
        { "abilities_file", record.abilities }, { "music", record.music }, { "video", record.video },
        { "attires", distinct_attires(record) }, { "looks", looks },
        { "shared_moveset", record.moves && shared_moves_.count(record.moves) > 0 },
    };
}

}  // namespace ri

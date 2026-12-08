#include "ri_saturdaynight.h"
#include "ri_mips.h"
#include <algorithm>
#include <set>

namespace ri {
namespace {

constexpr uint32_t FILE_TABLE = 0x03E00000, BOUNDARIES = 0x3049, FILE_BASE = 0x144AA0;
constexpr uint32_t PRIMARY_BOUNDARIES = 0x2878, PRIMARY_END = 0x01012112, DATA_END = 0x03E1AB32;
constexpr size_t FILE_LIMIT = 0x400000;
constexpr int PILOT_SLOT = 31, PILOT_SOURCE_ID = 0x0503, PILOT_MOVES = 986, PILOT_ABILITIES = 985;
constexpr int ROSTER_RECORDS = 76, EDIT_FIRST = 51, EDIT_LAST = 66, MANAGER_BLOCK_FIRST = 67;
struct Segment { uint32_t address, offset, length; };
constexpr Segment SEGMENTS[] = {
    { 0x80000400, 0x1000, FILE_BASE - 0x1000 },
    { 0x80400000, 0x01EFE000, 0x8000 },     // bounded observation; the DMA extent is unknown
};

ojson preview_manifest(const char* state) {
    const auto& game = *game_info(SATURDAY_NIGHT_GAME);
    return {
        { "schema", SATURDAY_NIGHT_PREVIEW_VERSION },
        { "profile", game.name }, { "source_game", SATURDAY_NIGHT_TITLE },
        { "state", state }, { "registered", false },
        { "expected_sha1", game.sha1 }, { "expected_sha256", game.sha256 },
        { "pilot_id", SATURDAY_NIGHT_PILLMAN_ID },
    };
}

}  // namespace

SaturdayNightRom::SaturdayNightRom(std::span<const uint8_t> rom) : rom_(rom) {
    if (rom.size() != game_info(SATURDAY_NIGHT_GAME)->exact_size || be32(rom.data()) != 0x80371240)
        fail("Saturday Night: expected the 64 MiB ROM in normalized big-endian order");
    uint32_t previous = 0;
    for (uint32_t i = 0; i < BOUNDARIES; i++) {
        const uint32_t offset = be32(rom.data() + FILE_TABLE + 4 * i) & ~1u;
        if (offset > DATA_END - FILE_BASE || (i == 0 ? offset != 0 : offset <= previous))
            fail("Saturday Night: invalid file table boundary %u", i);
        if (i == PRIMARY_BOUNDARIES - 1 && offset != PRIMARY_END - FILE_BASE)
            fail("Saturday Night: unexpected first bank boundary");
        previous = offset;
    }
    if (previous != DATA_END - FILE_BASE) fail("Saturday Night: unexpected end of the file data");
    records_ = read_roster();
}

std::span<const uint8_t> SaturdayNightRom::mapped(uint32_t address) const {
    for (const auto& segment : SEGMENTS) {
        const uint32_t offset = address - segment.address;
        if (offset < segment.length) return rom_.subspan(segment.offset + offset, segment.length - offset);
    }
    return {};
}

std::span<const uint8_t> SaturdayNightRom::stored(uint32_t id, bool& compressed) const {
    if (id == 0 || id >= BOUNDARIES) fail("Saturday Night: file ID %u is outside the table", id);
    const uint32_t start = be32(rom_.data() + FILE_TABLE + 4 * (id - 1));
    const uint32_t end = be32(rom_.data() + FILE_TABLE + 4 * id) & ~1u;
    compressed = (start & 1) != 0;
    return rom_.subspan(FILE_BASE + (start & ~1u), end - (start & ~1u));
}

Bytes SaturdayNightRom::file(uint32_t id) const {
    bool compressed;
    const auto data = stored(id, compressed);
    if (data.size() > FILE_LIMIT) fail("Saturday Night: file %u exceeds the size limit", id);
    if (!compressed) return Bytes(data.begin(), data.end());
    const uint32_t size = data.size() >= 4 ? be32(data.data()) : 0;
    if (size == 0 || size >= FILE_LIMIT) fail("Saturday Night: invalid compressed size in file %u", id);
    try {
        return aki_lzss(data.data(), data.size(), size, true);
    } catch (const Error& e) {
        fail("Saturday Night: file %u: %s", id, e.what());
    }
}

std::vector<WmRecord> SaturdayNightRom::read_roster() const {
    auto records = wm_roster([&](uint32_t address) { return mapped(address); }, 64);
    if (records.size() != ROSTER_RECORDS) fail("Saturday Night: unexpected roster size");
    std::set<int> ids;
    for (const auto& record : records) {
        if (record.ord != record.k || !ids.insert(record.id).second)
            fail("Saturday Night: unexpected ordinal or duplicate source ID at slot %d", record.k);
        const bool edit = record.k >= EDIT_FIRST && record.k <= EDIT_LAST;
        const bool dummy = record.k == 0 || record.k == ROSTER_RECORDS - 1;
        if (edit || dummy) {
            const int expected = edit ? 0x0C01 + record.k - EDIT_FIRST : (record.k == 0 ? 0 : 0x0A09);
            if (record.id != expected || record.moves || record.abilities)
                fail("Saturday Night: invalid edit or dummy record at slot %d", record.k);
            continue;
        }
        // The source Select separates IDs 0x0A01–0x0A08 from the active wrestler groups.
        if (record.raw_name.empty() ||
            (record.k >= MANAGER_BLOCK_FIRST && record.id != 0x0A01 + record.k - MANAGER_BLOCK_FIRST))
            fail("Saturday Night: unexpected named record at slot %d", record.k);
        bool moves_compressed, abilities_compressed;
        const auto moves = stored(record.moves, moves_compressed);
        const auto abilities = stored(record.abilities, abilities_compressed);
        if (moves.size() != 200 || abilities.size() != 30 || moves_compressed || abilities_compressed)
            fail("Saturday Night: invalid move or ability file at roster slot %d", record.k);
    }
    const WmRecord& pilot = records[PILOT_SLOT];
    std::string name, short_name;
    wm_names(pilot.raw_name, name, short_name);
    if (pilot.id != PILOT_SOURCE_ID || pilot.moves != PILOT_MOVES || pilot.abilities != PILOT_ABILITIES ||
        name != "FLYIN' BRIAN" || short_name != "PILLMAN")
        fail("Saturday Night: roster slot 31 does not match the Brian Pillman profile");
    return records;
}

WmRecord SaturdayNightRom::pillman() const { return roster().at(PILOT_SLOT); }
WmHackRole SaturdayNightRom::role(const WmRecord& record) const { return saturday_night_role(record); }
std::string SaturdayNightRom::id(const WmRecord& record) const { return saturday_night_id(record); }

SaturdayNightRole saturday_night_role(const WmRecord& e) {
    if (e.id == 0 || e.id == 0x0A09) return SaturdayNightRole::dummy;
    if (e.id >= 0x0C01 && e.id <= 0x0C10) return SaturdayNightRole::edit;
    if (e.id == 0x0A05 || e.id == 0x0A08) return SaturdayNightRole::valet;
    // The Assassin and Col. Parker have selectable records in the final wrestling group.
    if (e.id == 0x0904 || e.id == 0x0905) return SaturdayNightRole::manager;
    if (e.id >= 0x0A01 && e.id <= 0x0A08) return SaturdayNightRole::manager;
    return e.looks[0][0] == 7 ? SaturdayNightRole::woman : SaturdayNightRole::wrestler;
}

const char* saturday_night_role_name(SaturdayNightRole role) {
    switch (role) {
    case SaturdayNightRole::wrestler: return "wrestler";
    case SaturdayNightRole::woman: return "woman";
    case SaturdayNightRole::manager: return "manager";
    case SaturdayNightRole::valet: return "valet";
    case SaturdayNightRole::edit: return "edit";
    case SaturdayNightRole::dummy: return "dummy";
    }
    fail("Saturday Night: invalid roster role");
}

std::string saturday_night_id(const WmRecord& e) {
    if (e.id == PILOT_SOURCE_ID) return SATURDAY_NIGHT_PILLMAN_ID;
    return strf("%s_%04x", SATURDAY_NIGHT_GAME, e.id);
}

std::string saturday_night_text(const std::string& latin1) {
    std::string utf8;
    for (const unsigned char c : latin1) {
        if (c < 128) utf8 += char(c);
        else {
            utf8 += char(0xC0 | (c >> 6));
            utf8 += char(0x80 | (c & 0x3F));
        }
    }
    return utf8;
}

ojson saturday_night_relations(const std::vector<int>& abilities, const std::map<int, std::string>& stable_ids) {
    auto relations = ojson::array();
    for (int field = 31; field <= 34; ++field) {
        const int code = abilities.at(field);
        if (!code) continue;
        const auto id = stable_ids.find(code);
        relations.push_back({ { "source_field", field }, { "source_code", strf("0x%04X", code) },
            { "target_id", id == stable_ids.end() ? ojson(nullptr) : ojson(id->second) },
            { "setting", field == 34 ? "accompaniment" : "rival" },
            { "stock_support", id == stable_ids.end() ? "unknown_source_id" :
                (field == 34 ? "metadata_only" : "rivals_json_stable_id") } });
    }
    return relations;
}

Bytes SaturdayNightRom::ram_image() const {
    Bytes ram(Emu::SIZE);
    for (const auto& segment : SEGMENTS)
        std::memcpy(ram.data() + Emu::ix(segment.address), rom_.data() + segment.offset, segment.length);
    return ram;
}

ojson saturday_night_preview(Roms& roms, const fs::path& importer_data) {
    const auto rom = roms.rom(SATURDAY_NIGHT_GAME);
    if (!rom) {
        if (!roms.has_unsupported_version(SATURDAY_NIGHT_GAME)) return nullptr;
        auto report = preview_manifest("unsupported_fingerprint");
        report["message"] = "Use an exact local WCW Saturday Night Remastered USA v1.0 ROM in roms/. "
                            "Check the SHA-256 after normalizing it to big-endian order.";
        return report;
    }

    auto report = preview_manifest("blocked");
    report["message"] = "The standalone Windows tool can assemble the Brian Pillman pilot. "
                        "Startup scanning reports compatibility without installing the folder.";
    try {
        const SaturdayNightRom source(*rom);
        const WmRecord pilot = source.pillman();
        report["roster"] = { { "records", ROSTER_RECORDS }, { "with_moves_and_abilities", 58 },
            { "edit_placeholders", EDIT_LAST - EDIT_FIRST + 1 }, { "dummy", 2 },
            { "manager_block", { MANAGER_BLOCK_FIRST, ROSTER_RECORDS - 2 } },
            { "manager_block_roles_verified", false } };
        report["pilot"] = { { "source_slot", pilot.k }, { "source_id", "0x0503" },
            { "moves_file", pilot.moves }, { "ability_file", pilot.abilities }, { "look_records_validated", 4 } };
        report["file_table"] = { { "rom_offset", FILE_TABLE }, { "file_count", BOUNDARIES - 1 },
            { "extension_offset", FILE_TABLE + 4 * PRIMARY_BOUNDARIES } };
        Emu emu(source.ram_image(), true);
        const auto unpacked = wm_unpack_moves(emu, source.file(pilot.moves), source.file(pilot.abilities), 2'000'000);
        const auto& [slots, abilities] = unpacked;
        const auto occupied = std::count_if(slots.begin(), slots.end(), [](const MoveSlot& s) {
            return s.m != 0 && s.m != 0xFFFF;
        });
        if (occupied != 143) fail("Saturday Night: the source unpacker returned %d occupied slots; expected 143", int(occupied));
        report["source_decode"] = { { "instructions", emu.steps }, { "slots", slots.size() },
            { "occupied", occupied }, { "ability_fields", abilities.size() } };
        if (roms.rom("nomercy"))
            report["target_moves"] = saturday_night_move_candidates(roms, importer_data, source, unpacked);
        else
            report["target_moves"] = { { "status", "needs_nomercy_usa_rev_1" } };
    } catch (const std::exception& e) {
        report["state"] = "validation_failed";
        report["message"] = e.what();
    }
    return report;
}

}  // namespace ri

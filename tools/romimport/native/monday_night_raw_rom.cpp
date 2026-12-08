#include "monday_night_raw_rom.h"
#include "ri_mips.h"
#include <set>

namespace ri {
namespace {
constexpr uint32_t MAIN_RAM = 0x80000400, MAIN_ROM = 0x1000, MAIN_SIZE = 0x4B0C0;
constexpr uint32_t FILE_LIMIT = 0x400000;
constexpr int FIRST_NAMED_CAW = 51, FIRST_PLACEHOLDER = 59, LAST_PLACEHOLDER = 66;
} // namespace

MondayNightRawRom::MondayNightRawRom(std::span<const uint8_t> rom)
    : rom_(rom), bank_(*game_info(MONDAY_NIGHT_RAW_GAME)) {
    if (rom.size() != bank_.exact_size || be32(rom.data()) != 0x80371240)
        fail("Monday Night Raw: unexpected size or byte order");
    const uint32_t bank_size = bank_.table - bank_.base;
    uint32_t previous = 0;
    for (uint32_t i = 0; i < bank_.entries; ++i) {
        const uint32_t offset = be32(rom.data() + bank_.table + 4 * i) & ~1u;
        const bool empty_file = i == 5279 || i == 5280;
        if (offset > bank_size || (i == 0 || empty_file ? offset != previous : offset <= previous))
            fail("Monday Night Raw: invalid AKI file boundary %u", i);
        previous = offset;
    }
    if (previous != bank_size) fail("Monday Night Raw: unexpected end of the file data");
    records_ = wm_roster([&](uint32_t address) {
        const uint32_t offset = address - MAIN_RAM;
        return offset < MAIN_SIZE ? rom_.subspan(MAIN_ROM + offset, MAIN_SIZE - offset) : std::span<const uint8_t>();
    }, 64);
    std::set<int> ids;
    size_t count = 0;
    for (const auto& record : records_) {
        if (record.ord != record.k || !ids.insert(record.id).second)
            fail("Monday Night Raw: unexpected ordinal or duplicate ID at roster slot %d", record.k);
        if (record.k >= FIRST_NAMED_CAW && record.k <= LAST_PLACEHOLDER && record.id != 0x0C01 + record.k - FIRST_NAMED_CAW)
            fail("Monday Night Raw: unexpected ID at former Edit slot %d", record.k);
        if (!installable(role(record))) {
            if (record.k != 0 && (record.moves || record.abilities))
                fail("Monday Night Raw: the unused Edit slot %d has unexpected data", record.k);
            continue;
        }
        if (record.raw_name.empty() || !record.moves || !record.abilities ||
            file(record.moves).size() != 200 || file(record.abilities).size() != 30 ||
            record.music > 47 || record.video > 47)
            fail("Monday Night Raw: invalid named roster record %d", record.k);
        ++count;
    }
    if (records_.size() != 76 || records_[0].id != 0 || count != 67)
        fail("Monday Night Raw: unexpected roster size");
}

Bytes MondayNightRawRom::file(uint32_t id) const {
    if (id == 0 || id >= bank_.entries) fail("Monday Night Raw: file ID %u is outside the table", id);
    const uint32_t start = be32(rom_.data() + bank_.table + 4 * (id - 1));
    const uint32_t end = be32(rom_.data() + bank_.table + 4 * id) & ~1u;
    const auto data = rom_.subspan(bank_.base + (start & ~1u), end - (start & ~1u));
    if (data.size() > FILE_LIMIT) fail("Monday Night Raw: file %u exceeds the size limit", id);
    if ((start & 1) == 0) return Bytes(data.begin(), data.end());
    const uint32_t size = data.size() >= 4 ? be32(data.data()) : 0;
    if (size == 0 || size >= FILE_LIMIT) fail("Monday Night Raw: invalid compressed size in file %u", id);
    try {
        return aki_lzss(data.data(), data.size(), size, true);
    } catch (const Error& e) {
        fail("Monday Night Raw: file %u: %s", id, e.what());
    }
}

Bytes MondayNightRawRom::ram_image() const {
    Bytes ram(Emu::SIZE);
    std::memcpy(ram.data() + Emu::ix(MAIN_RAM), rom_.data() + MAIN_ROM, MAIN_SIZE);
    return ram;
}

WmHackRole MondayNightRawRom::role(const WmRecord& record) const {
    if (record.k == 0) return WmHackRole::dummy;
    if (record.k >= FIRST_PLACEHOLDER && record.k <= LAST_PLACEHOLDER) return WmHackRole::edit;
    // Identified by the named roster and the decoded accompaniment links in this version.
    switch (record.id) {
    case 0x0103: case 0x010B: case 0x0A06: case 0x0A09: return WmHackRole::manager;
    case 0x0A08: return WmHackRole::valet;
    default: return record.looks[0][0] == 7 ? WmHackRole::woman : WmHackRole::wrestler;
    }
}

std::string MondayNightRawRom::id(const WmRecord& record) const {
    return strf("%s_%04x", game(), record.id);
}

} // namespace ri

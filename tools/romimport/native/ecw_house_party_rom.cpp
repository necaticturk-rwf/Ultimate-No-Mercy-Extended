#include "ecw_house_party_rom.h"
#include "ri_mips.h"
#include <set>

namespace ri {
namespace {
constexpr uint32_t MAIN_RAM = 0x80000400, MAIN_ROM = 0x1000, MAIN_SIZE = 0x4B0C0;
constexpr size_t FILE_LIMIT = 0x400000;
}

EcwHousePartyRom::EcwHousePartyRom(std::span<const uint8_t> rom)
    : rom_(rom), bank_(*game_info(ECW_HOUSE_PARTY_GAME)) {
    if (rom.size() != bank_.exact_size || be32(rom.data()) != 0x80371240)
        fail("ECW House Party: unexpected ROM size or byte order");
    const uint32_t bank_size = bank_.table - bank_.base;
    uint32_t previous = 0;
    for (uint32_t i = 0; i < bank_.entries; ++i) {
        const uint32_t offset = be32(rom.data() + bank_.table + 4 * i) & ~1u;
        if (offset > bank_size || (i == 0 ? offset != 0 : offset <= previous))
            fail("ECW House Party: invalid file boundary %u", i);
        previous = offset;
    }
    if (previous != bank_size) fail("ECW House Party: unexpected end of the AKI file bank");
    records_ = wm_roster([&](uint32_t address) {
        const uint32_t offset = address - MAIN_RAM;
        return offset < MAIN_SIZE ? rom_.subspan(MAIN_ROM + offset, MAIN_SIZE - offset) : std::span<const uint8_t>();
    }, 96);

    std::set<int> ids;
    size_t eligible = 0;
    for (const auto& record : records_) {
        if (record.ord != record.k || !ids.insert(record.id).second)
            fail("ECW House Party: invalid roster identity at slot %d", record.k);
        if (!installable(role(record))) {
            if (record.moves || record.abilities)
                fail("ECW House Party: excluded roster slot %d contains a moveset", record.k);
            continue;
        }
        const size_t moves_size = record.id == 0x0A01 ? 180 : 200;
        if (record.raw_name.empty() || !record.moves || !record.abilities ||
            file(record.moves).size() != moves_size || file(record.abilities).size() != 30 ||
            record.music > 47 || record.video != 0)
            fail("ECW House Party: invalid roster data at slot %d", record.k);
        ++eligible;
    }
    if (records_.size() != 76 || eligible != 64)
        fail("ECW House Party: unexpected roster size");
}

Bytes EcwHousePartyRom::file(uint32_t id) const {
    if (id == 0 || id >= bank_.entries) fail("ECW House Party: invalid file ID %u", id);
    const uint32_t start = be32(rom_.data() + bank_.table + 4 * (id - 1));
    const uint32_t end = be32(rom_.data() + bank_.table + 4 * id) & ~1u;
    const auto data = rom_.subspan(bank_.base + (start & ~1u), end - (start & ~1u));
    if (data.size() > FILE_LIMIT) fail("ECW House Party: file %u exceeds the size limit", id);
    if (!(start & 1)) return Bytes(data.begin(), data.end());
    const uint32_t size = data.size() >= 4 ? be32(data.data()) : 0;
    if (size == 0 || size >= FILE_LIMIT) fail("ECW House Party: invalid decoded size for file %u", id);
    return aki_lzss(data.data(), data.size(), size, true);
}

Bytes EcwHousePartyRom::ram_image() const {
    Bytes ram(Emu::SIZE);
    std::memcpy(ram.data() + Emu::ix(MAIN_RAM), rom_.data() + MAIN_ROM, MAIN_SIZE);
    return ram;
}

WmHackRole EcwHousePartyRom::role(const WmRecord& record) const {
    if (record.id == 0 || record.id == 0x0A09) return WmHackRole::dummy;
    if (record.id >= 0x0C07 && record.id <= 0x0C10) return WmHackRole::edit;
    switch (record.id) {
    case 0x0A04: case 0x0A05: return WmHackRole::manager;
    case 0x0A02: case 0x0A03: case 0x0A06: return WmHackRole::valet;
    default: return record.looks[0][0] == 7 ? WmHackRole::woman : WmHackRole::wrestler;
    }
}

std::string EcwHousePartyRom::id(const WmRecord& record) const {
    return strf("%s_%04x", game(), record.id);
}

} // namespace ri

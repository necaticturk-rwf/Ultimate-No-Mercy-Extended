// ROM-free regression tests for the Saturday Night preview reader and its source unpacker.
#include "ri_mips.h"
#include "ri_saturdaynight.h"
#include "miniz.h"
#include <array>
#include <cstdio>

namespace {
using namespace ri;

constexpr uint32_t FILE_TABLE = 0x03E00000, FILE_BASE = 0x144AA0, RECORD = 0x80050000;
constexpr uint32_t RELOCATED_NAME = 0x80400100, NAME_ROM = 0x01EFE100;

void check(bool ok, const char* message) {
    if (!ok) fail("test failed: %s", message);
}

template<class F>
void rejects(const F& operation, const char* message) {
    try { operation(); } catch (const Error&) { return; }
    fail("unexpected success: %s", message);
}

uint8_t* main_address(Bytes& rom, uint32_t address) {
    return rom.data() + 0x1000 + (address - 0x80000400);
}

Bytes fixture() {
    Bytes rom(0x4000000, 0);
    put_be32(rom.data(), 0x80371240);
    uint32_t offset = 0;
    for (uint32_t id = 1; id <= 0x2877; id++) {
        const uint32_t size = id == 986 ? 200 : id == 985 ? 30 : 8;
        offset += size;
        put_be32(rom.data() + FILE_TABLE + 4 * id, offset);
    }
    put_be32(rom.data() + FILE_TABLE + 4 * 0x2877, 0x01012112 - FILE_BASE);
    offset = 0x03B00000 - FILE_BASE;
    for (uint32_t i = 0x2878; i < 0x3049; i++, offset += 8)
        put_be32(rom.data() + FILE_TABLE + 4 * i, offset);
    put_be32(rom.data() + FILE_TABLE + 4 * 0x3048, 0x03E1AB32 - FILE_BASE);

    // Entry 1 is a valid LZSS literal and entry 2 asks for more bytes than its payload encodes.
    rom[FILE_TABLE + 3] |= 1;
    rom[FILE_TABLE + 7] |= 1;
    put_be32(rom.data() + FILE_BASE, 1);
    rom[FILE_BASE + 4] = 1;
    rom[FILE_BASE + 5] = 0xAB;
    put_be32(rom.data() + FILE_BASE + 8, 100);

    constexpr uint32_t name = 0x80051000, look = 0x80052000;
    std::memcpy(main_address(rom, name), "TEST", sizeof("TEST"));
    std::memcpy(rom.data() + NAME_ROM, "FLYIN' BRIAN{PILLMAN}", sizeof("FLYIN' BRIAN{PILLMAN}"));
    for (uint32_t i = 0; i < 76; i++) {
        const uint32_t address = RECORD + 0x24 * i;
        put_be32(main_address(rom, 0x800411B0 + 4 * i), address);
        uint8_t* record = main_address(rom, address);
        const bool edit = i >= 51 && i <= 66;
        const bool empty = i == 0 || i == 75;
        uint32_t id = i;
        if (i == 31) id = 0x0503;
        else if (i == 49 || i == 50) id = 0x0904 + i - 49;
        else if (edit) id = 0x0C01 + i - 51;
        else if (i >= 67) id = 0x0A01 + i - 67;
        put_be32(record, i == 31 ? RELOCATED_NAME : name);
        put_be16(record + 4, id);
        put_be16(record + 6, i);
        if (!empty && !edit) {
            put_be16(record + 12, 986);
            put_be16(record + 14, 985);
        }
        for (uint32_t k = 0; k < 4; k++) put_be32(record + 0x14 + 4 * k, look + 0x24 * k);
    }
    return rom;
}

void test_primary() {
    const Bytes rom = fixture();
    const SaturdayNightRom primary(rom);
    const auto roster = primary.roster();
    const WmRecord& pilot = roster.at(31);
    check(pilot.id == 0x0503 && pilot.moves == 986 && pilot.abilities == 985, "pilot identity");
    check(saturday_night_id(pilot) == SATURDAY_NIGHT_PILLMAN_ID, "pilot folder identity remains stable");
    check(saturday_night_id(roster[1]) == "saturday_night_usa_1_0_0001", "source-specific folder identity");
    std::array<int, 6> roles{};
    for (const auto& entry : roster) ++roles.at(static_cast<size_t>(saturday_night_role(entry)));
    check(roles == std::array{ 48, 0, 8, 2, 16, 2 }, "48 wrestlers, 8 managers, 2 valets, 16 edit slots, 2 dummies");
    for (const auto& look : pilot.looks) check(look.size() == 36, "four bounded looks");
    check(primary.file(0x2879).size() == 8, "extended file range");
    rejects([&] { primary.file(0x2878); }, "padding between banks exceeds the file allocation limit");
    check(primary.file(1) == Bytes{ 0xAB }, "LZSS literal");
    rejects([&] { primary.file(2); }, "truncated LZSS");
    rejects([&] { primary.file(0); }, "zero file ID");
    rejects([&] { primary.file(0x3049); }, "file beyond the final boundary");
    rejects([&] { SaturdayNightRom short_rom(std::span<const uint8_t>(rom).first(0x1000)); }, "wrong ROM size");
    {
        Bytes invalid = rom;
        put_be32(invalid.data() + FILE_TABLE + 4, 0);
        rejects([&] { SaturdayNightRom non_increasing(invalid); }, "non-increasing boundary");
        put_be32(invalid.data() + FILE_TABLE + 4, 0x04000000);
        rejects([&] { SaturdayNightRom outside(invalid); }, "boundary outside primary data");
    }
    {
        Bytes invalid = rom;
        uint8_t* pilot_record = main_address(invalid, RECORD + 31 * 0x24);
        put_be32(pilot_record, 0x80407FFF);
        invalid[0x01F05FFF] = 'X';
        rejects([&] { SaturdayNightRom(invalid).pillman(); }, "unterminated name at relocated window end");
        put_be32(pilot_record, RELOCATED_NAME);
        put_be32(pilot_record + 0x14, 0x80408000);
        rejects([&] { SaturdayNightRom(invalid).pillman(); }, "look outside relocated window");
        put_be32(pilot_record + 0x14, 0x80052000);
        put_be16(pilot_record + 14, 0);
        rejects([&] { SaturdayNightRom(invalid).pillman(); }, "missing ability file");
        put_be16(pilot_record + 14, 985);
        put_be16(pilot_record + 4, 30);
        rejects([&] { SaturdayNightRom(invalid).pillman(); }, "duplicate source ID");
    }
}

void test_unpack() {
    Bytes ram(Emu::SIZE);
    // Tiny synthetic routine, using the same arguments as the real WM unpacker.
    const uint32_t instructions[] = { 0x94880000, 0xA4A80000, 0x90890002, 0xA0A90002,
                                      0x94C80000, 0xA4E80000, 0x03E00008, 0 };
    for (size_t i = 0; i < std::size(instructions); i++)
        put_be32(ram.data() + 0x4D0C + 4 * i, instructions[i]);
    Emu emu(ram, true);
    const auto decoded = wm_unpack_moves(emu, { 0x12, 0x34, 1 }, { 0xFF, 0xFE }, 100);
    check(emu.steps == 8 && decoded.first.size() == 292 && decoded.second.size() == 50, "unpack size and budget");
    check(decoded.first[0] == MoveSlot{ 0x1234, 1, 0, 0 } && decoded.second[0] == -2, "move flags and signed ability");
    rejects([&] { emu.r32(0x807FFFFF); }, "read across the RAM boundary");
    rejects([&] { emu.w16(0xA0800000, 0); }, "unmapped write");
    const Bytes cartridge{ 0x12, 0x34, 0x56, 0x78 };
    emu.map_cartridge_words(0xB1F00000, cartridge);
    check(emu.r32(0xB1F00000) == 0x12345678, "mapped cartridge read");
    rejects([&] { emu.w32(0xB1F00000, 0); }, "cartridge is read-only");
    rejects([&] { emu.r32(0xB1F00001); }, "cartridge read crossing the mapped end");
    rejects([&] { wm_unpack_moves(emu, { 0x12, 0x34, 1 }, { 0xFF, 0xFE }, 2); }, "instruction limit");
}

void test_scan(const fs::path& dir) {
    Bytes wrong(0x40);
    put_be32(wrong.data(), 0x80371240);
    std::memcpy(wrong.data() + 0x20, "WCW Sat Night BAMP", sizeof("WCW Sat Night BAMP"));
    const auto roms_dir = dir / "roms";
    const auto existing_wrestler = dir / "wrestlers" / "existing" / "wrestler.json";
    const auto existing_save = dir / "saves" / "test.sav";
    const Bytes wrestler{ 'u', 's', 'e', 'r' }, save{ 's', 'a', 'v', 'e' };
    write_file(existing_wrestler, wrestler);
    write_file(existing_save, save);
    Bytes swapped = wrong;
    for (size_t i = 0; i < swapped.size(); i += 2) std::swap(swapped[i], swapped[i + 1]);
    write_file(roms_dir / "test.v64", swapped);
    const std::string title = "nested/test.z64";
    mz_zip_archive zip{};
    check(mz_zip_writer_init_heap(&zip, 0, 0), "initialize synthetic ZIP");
    const bool added = mz_zip_writer_add_mem(&zip, title.c_str(), wrong.data(), wrong.size(), 0);
    void* zip_bytes = nullptr;
    size_t zip_size = 0;
    const bool finalized = added && mz_zip_writer_finalize_heap_archive(&zip, &zip_bytes, &zip_size);
    mz_zip_writer_end(&zip);
    check(finalized, "write synthetic ZIP");
    write_file(roms_dir / "test.zip", zip_bytes, zip_size);
    mz_free(zip_bytes);
    Bytes same_size = fixture();
    std::memcpy(same_size.data() + 0x20, wrong.data() + 0x20, 20);
    write_file(roms_dir / "same-size.z64", same_size);
    check(read_rom_file(roms_dir / "test.v64") == wrong && read_rom_file(roms_dir / "test.zip") == wrong,
          "normalization and bounded ZIP read");
    Roms first(roms_dir), second(roms_dir);
    const auto a = saturday_night_preview(first, dir);
    const auto b = saturday_night_preview(second, dir);
    check(a == b && a["state"] == "unsupported_fingerprint" && a["registered"] == false, "repeat scan fails closed");
    check(!first.files("wm2000") && !first.files("baddblood") && !first.files(SATURDAY_NIGHT_GAME),
          "Saturday Night is not a retail or Badd Blood profile");
    check(first.path(SATURDAY_NIGHT_GAME).empty(), "the expected size and title cannot substitute for the fingerprint");
    check(read_file(roms_dir / "test.v64") == swapped && read_file(existing_wrestler) == wrestler &&
          read_file(existing_save) == save && !fs::exists(dir / "content"), "reads leave user files and ROM alone");
    Roms empty(dir / "empty");
    check(saturday_night_preview(empty, dir).is_null(), "absent ROM leaves no manifest");
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        test_primary();
        test_unpack();
        test_scan(argv[1]);
        puts("Saturday Night: all synthetic reader, unpacker and scan cases passed");
        return 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}

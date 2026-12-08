#include "ri_mips.h"
#include "ri_place.h"
#include "ri_saturdaynight.h"
#include "ri_wmimport.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
using namespace ri;

// Select and match load different overlays. The offsets below address the Saturday Night ROM itself.
constexpr uint32_t SELECT_VRAM = 0x800E1BB0, MATCH_VRAM = 0x800E1BA0;
constexpr uint32_t ROSTER = 0x80400000, COSTUMES = 0x80410000, RECORDS = 0x80294A10;
constexpr uint32_t HAND_KINDS = 0x80041CC4, MODEL_SCALE = 0x8005B138;
constexpr uint32_t SELECT_SIZE = 0x27210, MATCH_SIZE = 0x72372;
constexpr uint32_t HEAP_START = 0x80600000, MODEL_POOL = 0x80700000;
constexpr int PILLMAN_PARTS = 20;

struct SaturdayNightEmu : Emu {
    uint32_t heap = HEAP_START;
    SaturdayNightEmu(const Bytes& ram, const SaturdayNightRom& rom) : Emu(ram, true) {
        map_cartridge_words(0xB1F00000, rom.bytes().subspan(0x01F00000, 0x5454));
        hooks[0x80000898] = [this](Emu& e) {
            if (e.r[4] > MODEL_POOL - heap || ((e.r[4] + 15) & ~15u) > MODEL_POOL - heap)
                fail("Saturday Night: the model loader ran out of scratch RAM");
            e.r[2] = heap;
            heap += (e.r[4] + 15) & ~15u;
            return true;
        };
        hooks[0x800009A0] = [](Emu&) { return true; };
        auto file = [&rom](Emu& e, bool load) {
            const Bytes data = rom.file(e.r[5] & 0xFFFF);
            e.w32(e.r[4] + 8, (uint32_t)data.size());
            if (load) e.wbytes(e.r[6], data);
            e.r[2] = e.r[4];
            return true;
        };
        hooks[0x80003DD4] = [file](Emu& e) { return file(e, false); };
        hooks[0x80003E98] = [file](Emu& e) { return file(e, true); };
        auto no_audio = [](Emu& e) { e.r[2] = 0; return true; };
        hooks[0x8002A250] = no_audio;
        hooks[0x8002A2C0] = no_audio;
    }
};

struct Captures {
    std::array<WmCapture, 4> costumes;
    std::array<Bytes, 4> hand_kinds;
    std::array<float, 4> scales;
    ojson report;
};

void copy_rom(Bytes& image, uint32_t address, const SaturdayNightRom& source, uint32_t offset, size_t size) {
    std::memcpy(image.data() + Emu::ix(address), source.bytes().data() + offset, size);
}

Captures capture(const SaturdayNightRom& source, const WmRecord& pilot) {
    Bytes image(Emu::SIZE);
    copy_rom(image, 0x80000400, source, 0x1000, 0x4B0C0);
    // Cart copies made by the boot stub and the roster initialization trampoline in this revision.
    copy_rom(image, 0x8040C000, source, 0x03D50000, 0x4000);
    copy_rom(image, 0x80520000, source, 0x03D54000, 0xB20);
    copy_rom(image, 0x8043E180, source, 0x01F0502C, 0x428);
    copy_rom(image, SELECT_VRAM, source, 0x4C180, SELECT_SIZE);
    SaturdayNightEmu select(image, source);
    select.call(0x8043E180, {}, {}, 0x807FF000, 600'000);
    const uint32_t record = select.r32(ROSTER + 4 * pilot.k);
    if (select.r16(record + 4) != pilot.id || select.r16(record + 12) != pilot.moves ||
        select.r16(record + 14) != pilot.abilities)
        fail("Saturday Night: relocated Pillman record does not match the ROM profile");
    select.call(0x800F6180, {}, {}, 0x807FF000, 2'000'000);
    select.w32(0x8004138C, RECORDS);
    select.call(0x8000ABE4, { (uint32_t)pilot.id, RECORDS + 188u * pilot.k }, {}, 0x807FF000, 500'000);

    Captures out;
    ojson details = ojson::array();
    std::set<std::string> descriptors;
    constexpr uint32_t PARTICIPANT = 0x807A0000, PART_SIZE = 244;
    for (uint32_t c = 0; c < 4; c++) {
        const uint32_t look = select.r32(record + 0x14 + 4 * c);
        if (select.rbytes(look, 36) != pilot.looks[c]) fail("Saturday Night: relocated costume %u differs from the source record", c + 1);
        const uint32_t costume = COSTUMES + 66u * (4u * pilot.k + c);
        select.call(0x8000A848, { costume, look }, {}, 0x807FF000, 300'000);
        select.wbytes(PARTICIPANT, Bytes(PART_SIZE));
        select.call(0x8000B048, { (uint32_t)pilot.id, c, PARTICIPANT }, {}, 0x807FF000, 500'000);
        const Bytes participant = select.rbytes(PARTICIPANT, PART_SIZE);

        image.assign(select.mem(), select.mem() + Emu::SIZE);
        copy_rom(image, MATCH_VRAM, source, 0xD2730, MATCH_SIZE);
        put_be32(image.data() + 0x55C10, MODEL_POOL);
        put_be32(image.data() + 0x56580, 0);
        std::memcpy(image.data() + 0x8DC30, participant.data(), participant.size());
        image[0x9E8F0] = uint8_t(c);
        for (size_t k = 0; k < 40; k++) put_be16(image.data() + 0xB0FC0 + 2 * k, k == 0 ? pilot.id : 0xFF);
        SaturdayNightEmu match(image, source);
        match.call(0x800144C0, { 0, (uint32_t)pilot.id, c }, {}, 0x807FF000, 2'000'000);

        const uint32_t bits = match.r32(MODEL_SCALE);
        float scale;
        std::memcpy(&scale, &bits, sizeof(scale));
        WmCapture cap = wm_capture(match.rbytes(0x80000000, Emu::SIZE), 0);
        int body_parts = 0;
        bool face = false;
        for (const auto& part : cap.parts) {
            if (part.k <= PILLMAN_PARTS) body_parts++;
            if (part.k == 20) face = part.tex && !part.tex->empty() && part.pal && !part.pal->empty();
        }
        const std::string digest = sha256_hex(cap.desc);
        if (body_parts != PILLMAN_PARTS || !face || !std::isfinite(scale) || scale < 0.9f || scale > 1.2f ||
            !descriptors.insert(digest).second)
            fail("Saturday Night: incomplete or duplicate capture for costume %u", c + 1);
        out.hand_kinds[c] = match.rbytes(HAND_KINDS, 0x40);
        if (pilot.looks[c][0] >= out.hand_kinds[c].size()) fail("Saturday Night: costume %u has an invalid hands index", c + 1);
        out.scales[c] = scale;
        out.costumes[c] = std::move(cap);
        details.push_back({ { "costume", c + 1 }, { "source_descriptor_sha256", digest },
            { "body_parts", body_parts }, { "face_has_texture_and_palette", face }, { "source_scale", scale },
            { "match_loader_instructions", match.steps } });
    }
    out.report = { { "source", SATURDAY_NIGHT_TITLE },
        { "source_sha256", game_info(SATURDAY_NIGHT_GAME)->sha256 }, { "id", SATURDAY_NIGHT_PILLMAN_ID },
        { "costumes", details } };
    return out;
}
} // namespace

// A conversion without importer data emits the model component. The stock game supplies the
// load map for the packed moveset when assembling a complete folder for a local compatibility test.
int saturday_night_model_command(ri::Roms& roms, const ri::fs::path* destination, const ri::fs::path* importer_data) {
    const auto rom = roms.rom(SATURDAY_NIGHT_GAME);
    if (!rom) fail("Put the exact WCW Saturday Night Remastered USA v1.0 ROM in the ROM directory.");
    const RomFiles* target = destination ? roms.files("nomercy") : nullptr;
    if (destination && (!target || sha1_hex(target->rom()) != game_info("nomercy")->sha1))
        fail("Model conversion needs a local WWF No Mercy USA Rev 1 ROM for target hands, wrist fitting and the portrait.");
    const SaturdayNightRom source(*rom);
    const WmRecord pilot = source.pillman();
    Captures captures = capture(source, pilot);
    if (destination) {
        std::vector<const WmCapture*> costumes;
        std::vector<const uint8_t*> kinds;
        for (size_t c = 0; c < captures.costumes.size(); c++) {
            costumes.push_back(&captures.costumes[c]);
            kinds.push_back(captures.hand_kinds[c].data());
        }
        WmModel model = wm_like_model([&](uint32_t id) { return source.file(id); }, *target,
                                      costumes, kinds, pilot, SATURDAY_NIGHT_PILLMAN_ID, true);
        const fs::path out = fs::absolute(*destination).lexically_normal();
        fs::path partial("_");
        partial += out.filename();
        partial += ".partial";
        const fs::path staging = out.parent_path() / partial;
        if (fs::exists(out) || !fs::create_directory(staging)) fail("Choose a new output directory with an existing parent.");
        try {
            captures.report["status"] = "model_component";
            captures.report["portrait"] = "head and shoulders rendered from each source costume";
            captures.report["pending"] = { "moveset_and_abilities", "folder_registration", "in_game_validation" };
            model_write(staging, model.descs, model.pool);
            for (int c = 0; c < 4; c++) {
                const Bytes portrait = photo_from_pool(model.descs[c], model.pool, *target);
                if (portrait.size() != 2080) fail("Saturday Night: costume %d portrait has the wrong size", c + 1);
                write_new_file(staging / (c == 0 ? "photo.bin" : strf("photo_c%d.bin", c)), portrait);
            }
            if (importer_data) {
                SaturdayNightMoves moves = saturday_night_moves(roms, *importer_data, source, pilot);
                fs::create_directory(staging / "moves");
                for (const auto& [name, bytes] : moves.animations) write_new_file(staging / "moves" / name, bytes);
                write_new_file(staging / "moves" / "movex.json", ojson{ {"moves", moves.own_moves} }.dump(2) + "\n");
                write_new_file(staging / "moves.json", moves.slots.dump(2) + "\n");
                ojson looks = ojson::array();
                for (int c = 0; c < 4; c++) looks.push_back(nm_plain_looks(pilot.looks[c][8], 0, c));
                const int size = std::clamp(int(std::lround((captures.scales[0] - 0.97) / 0.00047)), 0, 255);
                std::string name, short_name;
                wm_names(pilot.raw_name, name, short_name);
                const ojson wrestler = {
                    { "id", SATURDAY_NIGHT_PILLMAN_ID }, { "based_on", "0x0002" },
                    { "name", name }, { "short_name", short_name }, { "nick", nullptr },
                    { "height", pilot.height }, { "weight", pilot.weight }, { "size", size },
                    { "class", "wrestler" }, { "music", 0 }, { "video", 0 }, { "looks", looks },
                    { "model", "model/model.json" }, { "moveset", moves.packed_hex },
                    { "source", { { "game", SATURDAY_NIGHT_TITLE }, { "roster_index", pilot.k },
                        { "code", "0x0503" }, { "rom_sha256", game_info(SATURDAY_NIGHT_GAME)->sha256 } } }
                };
                write_new_file(staging / "wrestler.json", wrestler.dump(2) + "\n");
                captures.report["status"] = "stock_folder_pilot";
                captures.report["pending"] = { "in_game_validation" };
                captures.report["moveset"] = std::move(moves.report);
            }
            write_new_file(staging / "conversion.json", captures.report.dump(2) + "\n");
            if (fs::exists(out)) fail("The requested output directory already exists.");
            fs::rename(staging, out);
        } catch (...) {
            std::error_code ignored;
            fs::remove_all(staging, ignored);
            throw;
        }
    } else captures.report["status"] = "source_captures";
    if (importer_data) printf("Brian Pillman pilot folder written. See conversion.json for coverage and limitations.\n");
    else printf("%s\n", captures.report.dump(2).c_str());
    return 0;
}

int saturday_night_install_command(const ri::fs::path& game) {
    if (!fs::is_regular_file(game / "Ultimate No Mercy.exe")) fail("Choose the Ultimate No Mercy 0.87.0 game directory.");
    const fs::path wrestlers = game / "wrestlers";
    Taken taken;
    taken.scan(wrestlers);
    if (taken.holds(SATURDAY_NIGHT_PILLMAN_ID)) {
        printf("Brian Pillman is already present. His existing folder was kept.\n");
        return 0;
    }
    const fs::path collection = wrestlers / "Other" / "Saturday Night";
    const fs::path output = collection / SATURDAY_NIGHT_PILLMAN_ID;
    const fs::path data = game / "firstrun" / "romimport";
    if (!fs::is_regular_file(data / "loadmaps" / "van_sel.json"))
        fail("The game directory is missing 0.87.0's firstrun/romimport/loadmaps/van_sel.json.");
    Roms roms(game / "roms");
    if (!roms.rom(SATURDAY_NIGHT_GAME))
        fail("Put the exact WCW Saturday Night Remastered USA v1.0 ROM in the game's roms directory.");
    const auto target = roms.rom("nomercy");
    if (!target || sha1_hex(*target) != game_info("nomercy")->sha1)
        fail("Put WWF No Mercy USA Rev 1 in the game's roms directory.");
    fs::create_directories(collection);
    return saturday_night_model_command(roms, &output, &data);
}

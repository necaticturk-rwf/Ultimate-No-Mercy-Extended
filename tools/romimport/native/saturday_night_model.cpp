#include "roster_import.h"
#include "ecw_house_party_rom.h"
#include "hulkamania_rom.h"
#include "monday_night_raw_rom.h"
#include "ri_images.h"
#include "ri_mips.h"
#include "ri_place.h"
#include "ri_saturdaynight.h"
#include "ri_wmimport.h"
#include "ri_wmmedia.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
using namespace ri;

// These WM2000 builds load the same Select and match overlay ranges. Saturday Night also relocates roster data.
constexpr uint32_t SELECT_VRAM = 0x800E1BB0, MATCH_VRAM = 0x800E1BA0;
constexpr uint32_t RECORDS = 0x80294A10;
constexpr uint32_t HAND_KINDS = 0x80041CC4, MODEL_SCALE = 0x8005B138;
constexpr uint32_t SELECT_SIZE = 0x27210, MATCH_SIZE = 0x72372;
constexpr uint32_t HEAP_START = 0x80600000, MODEL_POOL = 0x80700000;
constexpr uint32_t HULKAMANIA_HEAP = 0x80615000;
// Hulkamania moved the costume workspace from 0x80090320 to 0x80450000 (lui 0x8045 at RAM 0x8000A5F4, 0x8000A6C0,
// 0x8000ADB4 and 0x8000AFC8) and walks a 0xD9-entry runtime roster table at 0x80400000.
constexpr uint32_t HULKAMANIA_COSTUMES = 0x80450000, HULKAMANIA_ROSTER = 0x80400000;
bool is_hulkamania(const WmHackRom& rom) { return std::string_view(rom.game()) == HULKAMANIA_BETA2_GAME; }
constexpr int BODY_PARTS = 20;

bool is_saturday_night(const WmHackRom& source) { return std::string_view(source.game()) == SATURDAY_NIGHT_GAME; }

struct WmHackEmu : Emu {
    uint32_t heap = HEAP_START;
    WmHackEmu(const Bytes& ram, const WmHackRom& rom) : Emu(ram, true) {
        if (is_saturday_night(rom)) map_cartridge_words(0xB1F00000, rom.bytes().subspan(0x01F00000, 0x5454));
        if (is_hulkamania(rom)) {
            // Hulkamania's Expansion Pak code reads the cartridge directly (lw from 0xB0000000 + offset) and keeps code
            // at 0x80614000..0x80614F00, so the scratch heap starts after it.
            map_cartridge_words(0xB0000000, rom.bytes());
            heap = HULKAMANIA_HEAP;
        }
        hooks[0x80000898] = [this](Emu& e) {
            if (e.r[4] > MODEL_POOL - heap || ((e.r[4] + 15) & ~15u) > MODEL_POOL - heap)
                fail("The source model loader ran out of scratch RAM");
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

void copy_rom(Bytes& image, uint32_t address, const WmHackRom& source, uint32_t offset, size_t size) {
    std::memcpy(image.data() + Emu::ix(address), source.bytes().data() + offset, size);
}

struct SelectImage { Bytes ram; uint32_t heap; };

SelectImage prepare_select(const WmHackRom& source) {
    // Hulkamania starts from its reconstructed RAM image: main segment, Expansion Pak copies and runtime roster table.
    const bool hulkamania = is_hulkamania(source);
    Bytes image = hulkamania ? source.ram_image() : Bytes(Emu::SIZE);
    if (!hulkamania) copy_rom(image, 0x80000400, source, 0x1000, 0x4B0C0);
    // Cart copies made by the boot stub and the roster initialization trampoline in this revision.
    const bool saturday = is_saturday_night(source);
    if (saturday) {
        copy_rom(image, 0x8040C000, source, 0x03D50000, 0x4000);
        copy_rom(image, 0x80520000, source, 0x03D54000, 0xB20);
        copy_rom(image, 0x8043E180, source, 0x01F0502C, 0x428);
    }
    copy_rom(image, SELECT_VRAM, source, 0x4C180, SELECT_SIZE);
    WmHackEmu select(image, source);
    if (saturday) select.call(0x8043E180, {}, {}, 0x807FF000, 600'000);
    select.call(0x800F6180, {}, {}, 0x807FF000, 2'000'000);
    select.w32(0x8004138C, RECORDS);
    return { Bytes(select.mem(), select.mem() + Emu::SIZE), select.heap };
}

Captures capture(const WmHackRom& source, const SelectImage& base, const WmRecord& wrestler) {
    WmHackEmu select(base.ram, source);
    select.heap = base.heap;
    const bool saturday = is_saturday_night(source);
    const bool hulkamania = is_hulkamania(source);
    const uint32_t roster = saturday ? 0x80400000 : hulkamania ? HULKAMANIA_ROSTER : 0x800411B0;
    const uint32_t costumes = saturday ? 0x80410000 : hulkamania ? HULKAMANIA_COSTUMES : 0x80090320;
    const uint32_t record = select.r32(roster + 4 * wrestler.k);
    if (select.r16(record + 4) != wrestler.id || select.r16(record + 12) != wrestler.moves ||
        select.r16(record + 14) != wrestler.abilities)
        fail("%s: loaded roster slot %d differs from the source record", source.title(), wrestler.k);
    select.call(0x8000ABE4, { (uint32_t)wrestler.id, RECORDS + 188u * wrestler.k }, {}, 0x807FF000, 500'000);
    Bytes image;

    Captures out;
    ojson details = ojson::array();
    std::set<std::string> descriptors;
    constexpr uint32_t PARTICIPANT = 0x807A0000, PART_SIZE = 244;
    for (uint32_t c = 0; c < 4; c++) {
        const uint32_t look = select.r32(record + 0x14 + 4 * c);
        if (select.rbytes(look, 36) != wrestler.looks[c])
            fail("%s: loaded costume %u differs from the source record", source.title(), c + 1);
        const uint32_t costume = costumes + 66u * (4u * wrestler.k + c);
        select.call(0x8000A848, { costume, look }, {}, 0x807FF000, 300'000);
        select.wbytes(PARTICIPANT, Bytes(PART_SIZE));
        select.call(0x8000B048, { (uint32_t)wrestler.id, c, PARTICIPANT }, {}, 0x807FF000, 500'000);
        const Bytes participant = select.rbytes(PARTICIPANT, PART_SIZE);

        image.assign(select.mem(), select.mem() + Emu::SIZE);
        copy_rom(image, MATCH_VRAM, source, 0xD2730, MATCH_SIZE);
        put_be32(image.data() + 0x55C10, MODEL_POOL);
        put_be32(image.data() + 0x56580, 0);
        std::memcpy(image.data() + 0x8DC30, participant.data(), participant.size());
        image[0x9E8F0] = uint8_t(c);
        for (size_t k = 0; k < 40; k++) put_be16(image.data() + 0xB0FC0 + 2 * k, k == 0 ? wrestler.id : 0xFF);
        WmHackEmu match(image, source);
        match.call(0x800144C0, { 0, (uint32_t)wrestler.id, c }, {}, 0x807FF000, 2'000'000);

        const uint32_t bits = match.r32(MODEL_SCALE);
        float scale;
        std::memcpy(&scale, &bits, sizeof(scale));
        WmCapture cap = wm_capture(match.rbytes(0x80000000, Emu::SIZE), 0);
        int body_parts = 0;
        bool face = false;
        for (const auto& part : cap.parts) {
            if (part.k <= BODY_PARTS) body_parts++;
            if (part.k == 20) face = part.tex && !part.tex->empty() && part.pal && !part.pal->empty();
        }
        const std::string digest = sha256_hex(cap.desc);
        if (body_parts != BODY_PARTS || !face || !std::isfinite(scale) || scale < 0.75f || scale > 1.5f)
            fail("%s: incomplete costume %u (parts %d, face %d, scale %.4f)", source.title(), c + 1, body_parts, face, scale);
        descriptors.insert(digest);
        out.hand_kinds[c] = match.rbytes(HAND_KINDS, 0x40);
        if (wrestler.looks[c][0] >= out.hand_kinds[c].size()) fail("%s: costume %u has an invalid hands index", source.title(), c + 1);
        out.scales[c] = scale;
        out.costumes[c] = std::move(cap);
        details.push_back({ { "costume", c + 1 }, { "source_descriptor_sha256", digest },
            { "body_parts", body_parts }, { "face_has_texture_and_palette", face }, { "source_scale", scale },
            { "match_loader_instructions", match.steps } });
    }
    out.report = { { "source", source.title() },
        { "source_sha256", game_info(source.game())->sha256 }, { "id", source.id(wrestler) },
        { "costumes", details }, { "distinct_source_descriptors", descriptors.size() } };
    return out;
}

const Bytes& model_file(const WmModel& model, const RomFiles& target, uint32_t id) {
    const Bytes& bytes = model.pool.ours(id) ? model.pool.get(id) : target(id);
    if (bytes.empty()) fail("An empty model file");
    return bytes;
}

void write_models(const fs::path& stage, const WmModel& model, const RomFiles& target, ojson& report) {
    if (model.descs.size() != 4) fail("Expected four target model descriptors");
    for (size_t c = 0; c < model.descs.size(); ++c) {
        const Bytes& desc = model.descs[c];
        if (desc.size() != DESC_SIZE) fail("Invalid target model descriptor");
        for (int part = 1; part < 28; ++part) {
            const int field = part_offset(part);
            const uint32_t mesh = be16(desc, field), tex = be16(desc, field + 2), pal = be16(desc, field + 4);
            if (mesh) model_file(model, target, mesh);
            if ((tex == 0) != (pal == 0)) fail("Incomplete texture pair in costume %zu part %d", c + 1, part);
            if (tex) {
                const Bytes& pixels = model_file(model, target, tex);
                const Bytes& colors = model_file(model, target, pal);
                if (pixels.size() < 8 || pixels.size() < tex_size(pixels.data()) || colors.size() < pal_size(pixels.data()))
                    fail("Truncated texture or palette in costume %zu part %d", c + 1, part);
            }
        }
        const Bytes portrait = photo_from_pool(desc, model.pool, target);
        if (portrait.size() != 2080 || !std::any_of(portrait.begin(), portrait.end(), [](uint8_t b) { return b != 0; }))
            fail("Invalid costume %zu portrait", c + 1);
        write_new_file(stage / (c == 0 ? "photo.bin" : strf("photo_c%zu.bin", c)), portrait);
        report["costumes"][c]["portrait_sha256"] = sha256_hex(portrait);
    }
    report["model_file_references_validated"] = true;
    report["model_files"] = model_write(stage, model.descs, model.pool);
    report["portrait"] = "head and shoulders rendered from each source costume";
}

void write_moves(const fs::path& stage, const SaturdayNightMoves& moves) {
    if (moves.packed_hex.size() != 432 || moves.slots.at("slots").size() != 292)
        fail("Saturday Night: invalid target moveset length");
    for (const auto& slot : moves.slots.at("slots")) {
        const auto& id = slot.at(0);
        if (id.is_string()) {
            const auto key = id.get<std::string>();
            if (!key.starts_with("own:") || !moves.own_moves.contains(key.substr(4)))
                fail("Saturday Night: unbound folder move");
        } else if (!id.is_number_integer() || id.get<int>() < 0 || id.get<int>() > 0xFFFF)
            fail("Saturday Night: invalid target move ID");
        for (int i = 1; i <= 3; ++i)
            if (!slot.at(i).is_number_integer() || slot.at(i).get<int>() < 0 || slot.at(i).get<int>() > 1)
                fail("Saturday Night: invalid target move flag");
    }
    for (const auto& move : moves.own_moves) {
        const auto check = [&](const ojson& files, size_t count) {
            if (files.at("anims").size() != count || files.at("records").size() != count)
                fail("Saturday Night: invalid animation set length");
            for (size_t i = 0; i < count; ++i) {
                const auto file = files.at("anims").at(i).get<std::string>();
                if (!moves.animations.contains(file) || moves.animations.at(file).size() < 4 ||
                    files.at("records").at(i).get<std::string>().size() != 72)
                    fail("Saturday Night: invalid animation dependency");
            }
        };
        const int base = move.at("on").get<int>();
        if (base <= 0 || base >= 0xFFFF) fail("Saturday Night: invalid animation carrier");
        check(move, 2);
        if (move.contains("then")) check(move.at("then"), 8);
    }
    fs::create_directory(stage / "moves");
    for (const auto& [name, bytes] : moves.animations) write_new_file(stage / "moves" / name, bytes);
    write_new_file(stage / "moves" / "movex.json", ojson{ {"moves", moves.own_moves} }.dump(2) + "\n");
    write_new_file(stage / "moves.json", moves.slots.dump(2) + "\n");
}

class WmHackSource final : public importer::SourceAdapter {
public:
    WmHackSource(Roms& roms, const fs::path& data, std::shared_ptr<const Bytes> image, std::unique_ptr<WmHackRom> source)
        : roms_(roms), data_(data), image_(std::move(image)), source_(std::move(source)),
          saturday_(is_saturday_night(*source_)), ecw_(std::string_view(source_->game()) == ECW_HOUSE_PARTY_GAME),
          hulkamania_(is_hulkamania(*source_)) {}

    const char* title() const override { return source_->title(); }
    void set_extra_fixes(unsigned fixes) { extra_fixes_ = fixes; }
    const char* page_name() const override {
        if (hulkamania_) return "HULKAMANIA 64";
        if (ecw_) return "ECW HOUSE PARTY";
        return saturday_ ? "SATURDAY NIGHT" : "MONDAY NIGHT RAW";
    }
    const char* collection_name() const override {
        if (hulkamania_) return "Hulkamania 64";
        if (ecw_) return "ECW House Party";
        return saturday_ ? page_name() : "Monday Night Raw";
    }

    std::string directory(const importer::Wrestler& wrestler) const override {
        if (saturday_ || ecw_ || hulkamania_) return wrestler.id;
        std::string slug;
        bool separate = false;
        for (char c : wrestler.name) {
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
            if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
                if (separate && !slug.empty()) slug += '_';
                slug += c;
                separate = false;
            } else {
                separate = true;
            }
        }
        return slug.empty() ? wrestler.id : wrestler.id + "_" + slug;
    }

    std::vector<importer::Wrestler> wrestlers() const override {
        std::vector<importer::Wrestler> out;
        for (const auto& record : source_->roster()) {
            const auto role = source_->role(record);
            if (!installable(role)) continue;
            std::string name, short_name;
            wm_names(record.raw_name, name, short_name);
            out.push_back({ source_->id(record), saturday_night_text(name), saturday_night_text(short_name),
                saturday_night_role_name(role), title() });
        }
        return out;
    }

    ojson write(const std::string& id, const fs::path& stage, importer::PolishProfile profile) override {
        for (const auto& record : source_->roster()) {
            if (source_->id(record) == id && installable(source_->role(record)))
                return write_wrestler(record, stage, true, profile);
        }
        fail("%s: unknown or excluded wrestler ID", title());
    }

    ojson write_wrestler(const WmRecord& wrestler, const fs::path& stage, bool full,
                       importer::PolishProfile profile = importer::PolishProfile::original) {
        if (!select_) select_ = std::make_unique<SelectImage>(prepare_select(*source_));
        Captures captures = capture(*source_, *select_, wrestler);
        auto& report = captures.report;
        if (stage.empty()) {
            report["status"] = "source_captures";
            return report;
        }
        const auto* target = roms_.files("nomercy");
        if (!target || sha1_hex(target->rom()) != game_info("nomercy")->sha1)
            fail("%s: No Mercy USA Rev 1 is required for the model and moveset", title());
        const std::string id = source_->id(wrestler);
        std::vector<const WmCapture*> costumes;
        std::vector<const uint8_t*> kinds;
        for (size_t c = 0; c < captures.costumes.size(); ++c) {
            costumes.push_back(&captures.costumes[c]);
            kinds.push_back(captures.hand_kinds[c].data());
        }
        auto model = wm_like_model([&](uint32_t id) { return source_->file(id); }, *target, costumes, kinds, wrestler, id, true);
        write_models(stage, model, *target, report);
        report["status"] = "model_component";
        if (full) {
            if (!moves_) moves_ = std::make_unique<WmHackMoveConverter>(roms_, data_, *source_);
            const auto moves = moves_->convert(wrestler, importer::move_fixes(profile) | extra_fixes_);
            write_moves(stage, moves);

            ojson looks = ojson::array();
            const auto role = source_->role(wrestler);
            for (int c = 0; c < 4; ++c) {
                const int body = wrestler.looks[c][0] == 7 ? 15 : wrestler.looks[c][8];
                looks.push_back(nm_plain_looks(body, 0, c));
            }
            const int size = std::clamp(int(std::lround((captures.scales[0] - 0.97) / 0.00047)), 0, 255);
            std::string name, short_name;
            wm_names(wrestler.raw_name, name, short_name);
            const ojson record = {
                { "id", id }, { "based_on", "0x0002" },
                { "name", saturday_night_text(name) }, { "short_name", saturday_night_text(short_name) }, { "nick", nullptr },
                { "height", wrestler.height }, { "weight", wrestler.weight }, { "size", size },
                { "class", saturday_night_role_name(role) }, { "music", 0 }, { "video", 0 }, { "looks", looks },
                { "model", "model/model.json" }, { "moveset", moves.packed_hex },
                { "source", { { "game", title() }, { "roster_index", wrestler.k },
                    { "code", strf("0x%04X", wrestler.id) }, { "rom_sha256", game_info(source_->game())->sha256 } } }
            };
            write_new_file(stage / "wrestler.json", record.dump(2) + "\n");
            report["assets"] = write_entrance(wrestler, stage);
            report["status"] = "stock_wrestler_folder";
            report["role"] = saturday_night_role_name(role);
            report["name"] = saturday_night_text(name);
            report["moveset"] = moves.report;
            report["move_dependencies_validated"] = true;
            if (hulkamania_) {
                report["hulkamania_profile"] = {{"selected", importer::profile_name(profile)},
                    {"effective", importer::profile_name(importer::PolishProfile::original)}};
            } else if (ecw_) {
                report["ecw_profile"] = {{"selected", importer::profile_name(profile)},
                    {"effective", importer::profile_name(importer::PolishProfile::original)},
                    {"additional_verified_rules", 0}};
            } else {
                report["combined_polish_v2"] = {{"schema", 1}, {"profile", importer::profile_name(profile)},
                    {"source_review", moves.review}};
            }
            if (!saturday_) {
                report["source_code"] = strf("0x%04X", wrestler.id);
                report["source_roster_index"] = wrestler.k;
                if (!hulkamania_) report["source_repurposed_edit_slot"] = wrestler.k >= 51 && wrestler.k <= (ecw_ ? 56 : 58);
                report["nickname"] = "no_independent_source_field";
            }
        }
        write_new_file(stage / "conversion.json", report.dump(2) + "\n");
        return report;
    }

    WmRecord pilot() const { return source_->roster().at(31); }

private:
    ojson write_entrance(const WmRecord& wrestler, const fs::path& stage) {
        ojson media = { { "music_slot", wrestler.music }, { "video_slot", wrestler.video },
            { "video_status", wrestler.video == 0 ? "none_in_source" : "source_clip_pending" } };
        if (!saturday_ && wrestler.video) {
            const uint32_t frame_list = be32(select_->ram.data() + 0x102070 + 12 * wrestler.video);
            if (!frame_list) {
                media["video_status"] = "no_source_frame_list";
            } else {
                try {
                    const auto clip = wm_video(*roms_.files(source_->game()), select_->ram, wrestler.video);
                    if (clip.bin.empty()) fail("The source frame list is empty");
                    write_new_file(stage / "video.bin", clip.bin);
                    media["video_status"] = "source_clip";
                    media["video"] = clip.about;
                } catch (const Error& e) {
                    media["video_status"] = "failed";
                    media["video_error"] = e.what();
                }
            }
        }
        const FolderTheme* theme;
        try {
            if (music_ram_.empty()) {
                Bytes ram = select_->ram;
                const auto banks = bank_place(ram, *image_, source_->game());
                put_be32(ram.data() + 0x571EC, banks.B);
                music_ram_ = std::move(ram);
            }
            const int sound = wm_theme_sound(music_ram_, wrestler.music);
            if (sound < 0) {
                media["music_status"] = "none_in_source";
                return media;
            }
            if (!themes_.contains(sound))
                themes_.emplace(sound, wm_theme_folder(*image_, music_ram_, wrestler.music));
            theme = &themes_.at(sound);
            if (theme->bin.empty() || theme->meta.size() != 0xD8)
                fail("%s: invalid converted entrance audio", title());
        } catch (const Error& e) {
            media["music_status"] = "failed";
            media["music_error"] = e.what();
            return media;
        }
        write_new_file(stage / "theme.bin", theme->bin);
        write_new_file(stage / "theme.meta", theme->meta);
        media["music_status"] = "source_theme";
        media["music"] = theme->about;
        media["music"]["slot"] = wrestler.music;
        return media;
    }

    Roms& roms_;
    fs::path data_;
    std::shared_ptr<const Bytes> image_;
    std::unique_ptr<WmHackRom> source_;
    bool saturday_, ecw_, hulkamania_;
    std::unique_ptr<SelectImage> select_;
    std::unique_ptr<WmHackMoveConverter> moves_;
    Bytes music_ram_;
    std::map<int, FolderTheme> themes_;
    unsigned extra_fixes_ = 0;
};
} // namespace

std::unique_ptr<importer::SourceAdapter> importer::saturday_night_source(Roms& roms, const fs::path& importer_data) {
    auto image = roms.rom(SATURDAY_NIGHT_GAME);
    if (!image) return {};
    auto source = std::make_unique<SaturdayNightRom>(*image);
    return std::make_unique<WmHackSource>(roms, importer_data, std::move(image), std::move(source));
}

std::unique_ptr<importer::SourceAdapter> importer::monday_night_raw_source(Roms& roms, const fs::path& importer_data) {
    auto image = roms.rom(MONDAY_NIGHT_RAW_GAME);
    if (!image) return {};
    auto source = std::make_unique<MondayNightRawRom>(*image);
    return std::make_unique<WmHackSource>(roms, importer_data, std::move(image), std::move(source));
}

std::unique_ptr<importer::SourceAdapter> importer::ecw_house_party_source(Roms& roms, const fs::path& importer_data) {
    auto image = roms.rom(ECW_HOUSE_PARTY_GAME);
    if (!image) return {};
    auto source = std::make_unique<EcwHousePartyRom>(*image);
    return std::make_unique<WmHackSource>(roms, importer_data, std::move(image), std::move(source));
}

int saturday_night_model_command(ri::Roms& roms, const ri::fs::path* destination, const ri::fs::path* importer_data) {
    const auto image = roms.rom(SATURDAY_NIGHT_GAME);
    if (!image) fail("Put the exact WCW Saturday Night Remastered USA v1.0 ROM in the ROM directory.");
    WmHackSource source(roms, importer_data ? *importer_data : fs::path{}, image, std::make_unique<SaturdayNightRom>(*image));
    if (!destination) {
        printf("%s\n", source.write_wrestler(source.pilot(), {}, false).dump(2).c_str());
        return 0;
    }
    const fs::path out = fs::absolute(*destination).lexically_normal();
    fs::path name("_");
    name += out.filename();
    name += ".partial";
    const fs::path stage = out.parent_path() / name;
    if (fs::exists(out) || !fs::create_directory(stage)) fail("Choose a new output directory with an existing parent.");
    try {
        const auto report = source.write_wrestler(source.pilot(), stage, importer_data != nullptr);
        if (fs::exists(out)) fail("The requested output directory already exists.");
        fs::rename(stage, out);
        if (importer_data) printf("Brian Pillman pilot folder written. See conversion.json for coverage and limitations.\n");
        else printf("%s\n", report.dump(2).c_str());
    } catch (...) {
        std::error_code ignored;
        fs::remove_all(stage, ignored);
        throw;
    }
    return 0;
}

int saturday_night_install_command(const ri::fs::path& game) {
    // Preserve the Phase 1 command and the existing wrestler ID.
    if (!fs::is_regular_file(game / "Ultimate No Mercy.exe")) fail("Choose the Ultimate No Mercy 0.87.0 game directory.");
    Taken taken;
    taken.scan(game / "wrestlers");
    if (taken.holds(SATURDAY_NIGHT_PILLMAN_ID)) {
        printf("Brian Pillman is already present. His existing folder was kept.\n");
        return 0;
    }
    const auto batch = importer::import_game(game, { SATURDAY_NIGHT_PILLMAN_ID }, {}, false);
    const auto& result = batch.at("wrestlers").at(0);
    if (result.at("status") == "failed") fail("%s", result.at("message").get<std::string>().c_str());
    if (result.at("status") == "existing") printf("Brian Pillman is already present. His existing folder was kept.\n");
    else printf("Brian Pillman pilot folder written. See conversion.json for coverage and limitations.\n");
    return 0;
}

// The Hulkamania 64 Beta 2 catalog adapter (hulkamania_source.cpp) writes its selected wrestlers through this.
std::unique_ptr<importer::SourceAdapter> importer::hulkamania_beta2_writer(Roms& roms, const fs::path& importer_data,
                                                                        std::shared_ptr<const Bytes> image, bool legacy) {
    auto source = std::make_unique<HulkamaniaBeta2Rom>(*image);
    source->set_legacy_image(legacy);
    auto writer = std::make_unique<WmHackSource>(roms, importer_data, std::move(image), std::move(source));
    if (legacy) writer->set_extra_fixes(WM_HACK_LEGACY_TAUNTS);
    return writer;
}

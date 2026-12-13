// Hulkamania 64 - Beta 2: the selective importer's catalog adapter.
//
// The wrestlers and arenas are read from the exact ROM and listed one by one, but none of them is converted yet: the
// hack loads its models, costumes and arena scenes through Expansion Pak code that is not reconstructed (see
// importer-research/hulkamania-beta2/ROM_ANALYSIS.md). Each entry is therefore reported as unsupported and nothing is
// written for it; the catalog never takes part in "import everything" runs.
#include "roster_import.h"
#include "hulkamania_rom.h"
#include "ri_saturdaynight.h"
#include <cstdio>

using namespace ri;

namespace {

constexpr char WRESTLER_NOTE[] =
    "Model ve kostümler Hulkamania'nın henüz çözülmemiş Expansion Pak koduyla yükleniyor; tam güreşçi klasörü "
    "üretilemediği için aktarım engellendi. Moveset dönüşümü yalnızca test klasöründe pilot olarak doğrulandı.";
constexpr char WM_VENUE_NOTE[] =
    "WrestleMania 2000'in statik arena tablosunu kullanıyor; geometri, texture, collision ve kamera dosyaları "
    "henüz doğrulanmadığı için aktarılmıyor.";
constexpr char RUNTIME_VENUE_NOTE[] =
    "Arena verisi Expansion Pak çalışma zamanı kodunda tutuluyor ve henüz çözülmedi; aktarılmıyor.";

class HulkamaniaSource final : public importer::SourceAdapter {
public:
    explicit HulkamaniaSource(std::shared_ptr<const Bytes> image)
        : image_(std::move(image)), rom_(std::make_unique<HulkamaniaBeta2Rom>(*image_)) {}

    const char* title() const override { return HULKAMANIA_BETA2_TITLE; }
    const char* page_name() const override { return "HULKAMANIA 64"; }
    const char* collection_name() const override { return "Hulkamania 64"; }
    bool explicit_selection_only() const override { return true; }
    ojson profile() const override { return rom_->profile(); }

    std::vector<importer::Wrestler> wrestlers() const override {
        std::vector<importer::Wrestler> out;
        for (const auto& record : rom_->roster()) {
            if (!installable(rom_->role(record))) continue;
            std::string name, short_name;
            wm_names(record.raw_name, name, short_name);
            importer::Wrestler w{ rom_->id(record), saturday_night_text(name), saturday_night_text(short_name),
                                  hulkamania_role_name(rom_->role(record)), title() };
            w.source_id = strf("0x%04X", record.id);
            w.slot = record.k;
            w.attires = rom_->distinct_attires(record);
            w.compatibility = "unsupported";
            w.importable = false;
            w.note = WRESTLER_NOTE;
            out.push_back(std::move(w));
        }
        return out;
    }

    std::vector<importer::Arena> arenas() const override {
        std::vector<importer::Arena> out;
        for (const auto& arena : rom_->arenas()) {
            importer::Arena a;
            a.id = rom_->arena_id(arena);
            a.name = arena.name;
            a.source = title();
            a.source_id = strf("%d", arena.slot);
            a.compatibility = "unsupported";
            a.note = arena.wm_venue_table ? WM_VENUE_NOTE : RUNTIME_VENUE_NOTE;
            a.components = { "name: doğrulandı",
                             arena.wm_venue_table ? "arena tablosu: WrestleMania 2000 statik" : "arena tablosu: çalışma zamanı",
                             "ring: çözülmedi", "giriş alanı: çözülmedi", "çevre: çözülmedi",
                             "collision: çözülmedi", "kamera: çözülmedi" };
            out.push_back(std::move(a));
        }
        return out;
    }

    ojson write(const std::string& id, const fs::path&, importer::PolishProfile) override {
        fail("%s: %s is listed for selection only; its model conversion is blocked.", title(), id.c_str());
    }

    const HulkamaniaBeta2Rom& rom() const { return *rom_; }

private:
    std::shared_ptr<const Bytes> image_;
    std::unique_ptr<HulkamaniaBeta2Rom> rom_;
};

std::shared_ptr<const Bytes> verified(Bytes bytes) {
    const auto* info = game_info(HULKAMANIA_BETA2_GAME);
    if (bytes.size() != info->exact_size || sha256_hex(bytes) != info->sha256) return {};
    return std::make_shared<const Bytes>(std::move(bytes));
}
}  // namespace

std::unique_ptr<importer::SourceAdapter> importer::hulkamania_beta2_source(Roms& roms, const fs::path&) {
    auto image = roms.rom(HULKAMANIA_BETA2_GAME);
    if (!image) return {};
    return std::make_unique<HulkamaniaSource>(std::move(image));
}

std::unique_ptr<importer::SourceAdapter> importer::hulkamania_beta2_source_file(const fs::path& rom_file) {
    Bytes bytes = read_rom_file(rom_file);
    if (bytes.empty()) fail("Seçilen dosya bir N64 ROM'u olarak okunamadı.");
    auto image = verified(std::move(bytes));
    if (!image) fail("Seçilen dosya doğrulanmış Hulkamania 64 - Beta 2 Release ROM'u değil (boyut veya SHA-256 eşleşmiyor).");
    return std::make_unique<HulkamaniaSource>(std::move(image));
}

// ri_cli hulkamania-scan <rom file | roms folder>: the full catalog, every runtime roster slot included.
int hulkamania_scan_command(const fs::path& source) {
    std::shared_ptr<const Bytes> image;
    if (fs::is_directory(source)) {
        Roms roms(source);
        image = roms.rom(HULKAMANIA_BETA2_GAME);
        if (!image) fail(roms.has_unsupported_version(HULKAMANIA_BETA2_GAME)
            ? "A Hulkamania 64 ROM was found, but not the verified Beta 2 Release fingerprint."
            : "No Hulkamania 64 - Beta 2 Release ROM was found in that folder.");
    } else {
        image = verified(read_rom_file(source));
        if (!image) fail("The file is not the verified Hulkamania 64 - Beta 2 Release ROM.");
    }
    HulkamaniaBeta2Rom rom(*image);
    ojson slots = ojson::array(), arenas = ojson::array();
    for (const auto& record : rom.roster()) slots.push_back(rom.wrestler_catalog_entry(record));
    for (const auto& arena : rom.arenas())
        arenas.push_back({ { "id", rom.arena_id(arena) }, { "slot", arena.slot }, { "name", arena.name },
                           { "compatibility", "unsupported" }, { "components", arena.components } });
    printf("%s\n", ojson{ { "profile", rom.profile() }, { "roster", slots }, { "arenas", arenas } }.dump(2).c_str());
    return 0;
}

// ri_cli hulkamania-pilot <roms folder> <importer data> <slot> <new output folder>: a moveset-only conversion
// pilot written to a fresh test folder. It is not a wrestler folder (no wrestler.json) and is never installed.
int hulkamania_pilot_command(const fs::path& roms_dir, const fs::path& importer_data, int slot, const fs::path& out) {
    Roms roms(roms_dir);
    auto image = roms.rom(HULKAMANIA_BETA2_GAME);
    if (!image) fail("No Hulkamania 64 - Beta 2 Release ROM was found in the ROM folder.");
    HulkamaniaBeta2Rom rom(*image);
    const WmRecord* record = nullptr;
    for (const auto& r : rom.roster()) if (r.k == slot && installable(rom.role(r))) record = &r;
    if (!record) fail("Roster slot %d is not a named Hulkamania wrestler.", slot);
    const fs::path target = fs::absolute(out).lexically_normal();
    if (fs::exists(target)) fail("Choose a new output folder.");
    std::string name, short_name;
    wm_names(record->raw_name, name, short_name);
    ojson pilot = { { "status", "moveset_only_pilot" }, { "installable", false },
                    { "reason", "model and costume capture are blocked by unreconstructed Expansion Pak code" },
                    { "source", rom.profile().at("sha256") }, { "id", rom.id(*record) }, { "slot", record->k },
                    { "name", name }, { "role", hulkamania_role_name(rom.role(*record)) },
                    { "slot_kind", hulkamania_slot_name(rom.slot_kind(*record)) } };
    try {
        WmHackMoveConverter converter(roms, importer_data, rom);
        const auto moves = converter.convert(*record, SN_ALL_FIXES | WM_HACK_POLISH_V2);
        pilot["moveset"] = { { "status", "converted" }, { "packed_hex", moves.packed_hex }, { "slots", moves.slots },
                             { "own_moves", moves.own_moves.size() }, { "animations", moves.animations.size() },
                             { "report", moves.report } };
    } catch (const Error& e) {
        pilot["moveset"] = { { "status", "failed" }, { "message", e.what() } };
    }
    fs::create_directory(target);
    write_new_file(target / "moveset_pilot.json", pilot.dump(2) + "\n");
    printf("%s: moveset %s. See %s.\n", name.c_str(), pilot["moveset"]["status"].get<std::string>().c_str(),
           (target / "moveset_pilot.json").string().c_str());
    return 0;
}

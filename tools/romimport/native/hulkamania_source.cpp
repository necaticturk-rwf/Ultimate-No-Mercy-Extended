// Hulkamania 64 - Beta 2: the selective importer's catalog adapter.
//
// The wrestlers and arenas are read from the exact ROM and listed one by one. Selected wrestlers are converted by the
// shared WrestleMania 2000-family writer, running the hack's own select and match code on its reconstructed Expansion
// Pak image (see importer-research/hulkamania-beta2/ROM_ANALYSIS.md). Arenas stay catalog-only. The catalog never
// takes part in "import everything" runs.
#include "roster_import.h"
#include "hulkamania_rom.h"
#include "ri_saturdaynight.h"
#include <cstdio>

using namespace ri;

namespace {

constexpr char WRESTLER_NOTE[] =
    "Model, kostümler, portreler ve hareket seti kaynak ROM'dan dönüştürülür. Kısmi: bazı kaynak hareket yuvalarının "
    "stok karşılığı yok ve giriş müziği bu kaynak için henüz dönüştürülmüyor (stok müzik kullanılır).";
// Named records whose conversion failed in the full-roster run with the verified ROM; they are listed, never written.
struct Blocked { uint16_t id; const char* note; };
constexpr Blocked BLOCKED[] = {
    { 0x0106, "Maç yükleyicisinde Hulkamania'nın giriş müziği yaması RAM dışına okuma yapıyor; model güvenle "
              "yakalanamadığı için aktarılmıyor." },
    { 0x0D0D, "Maç yükleyicisinde Hulkamania'nın giriş müziği yaması RAM dışına okuma yapıyor; model güvenle "
              "yakalanamadığı için aktarılmıyor." },
    { 0x0A08, "Kaynak duruş kodu 6 için doğrulanmış bir hedef karşılığı yok; hareket seti dönüştürülemediği için "
              "aktarılmıyor." },
};
const char* blocked_note(uint16_t id) {
    for (const auto& b : BLOCKED) if (b.id == id) return b.note;
    return nullptr;
}
// (2026-12-22) The user selected two arenas and found nothing in the game: the notes say so plainly. Evidence and the
// blocker: reports/hulkamania64-beta2/ARENA_EXTRACTION_REPORT.md.
constexpr char WM_VENUE_NOTE[] =
    "Bu sürümde oyuna EKLENMEZ. WrestleMania 2000'in statik arena tablosunu kullanıyor; No Mercy arena paketlerine "
    "dönüştürücü (geometri, texture, collision, kamera, seçim önizlemesi) henüz yok.";
constexpr char RUNTIME_VENUE_NOTE[] =
    "Bu sürümde oyuna EKLENMEZ. Arena verisi Expansion Pak çalışma zamanı kodunda tutuluyor; No Mercy arena paketlerine "
    "dönüştürücü henüz yok.";

class HulkamaniaSource final : public importer::SourceAdapter {
public:
    HulkamaniaSource(Roms& roms, const fs::path& data, std::shared_ptr<const Bytes> image)
        : roms_(roms), data_(data), image_(std::move(image)), rom_(std::make_unique<HulkamaniaBeta2Rom>(*image_)) {}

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
            if (const char* note = blocked_note(record.id)) {
                w.compatibility = "unsupported";
                w.importable = false;
                w.note = note;
            } else {
                w.compatibility = "partial";
                w.note = WRESTLER_NOTE;
            }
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

    std::string directory(const importer::Wrestler& wrestler) const override { return wrestler.id; }

    ojson write(const std::string& id, const fs::path& stage, importer::PolishProfile profile) override {
        for (const auto& record : rom_->roster()) {
            if (rom_->id(record) != id || !installable(rom_->role(record))) continue;
            if (blocked_note(record.id)) fail("%s: %s cannot be converted (see its note).", title(), id.c_str());
            if (!writer_) writer_ = importer::hulkamania_beta2_writer(roms_, data_, image_);
            return writer_->write(id, stage, profile);
        }
        fail("%s: unknown or excluded wrestler ID", title());
    }

    const HulkamaniaBeta2Rom& rom() const { return *rom_; }

private:
    Roms& roms_;
    fs::path data_;
    std::shared_ptr<const Bytes> image_;
    std::unique_ptr<HulkamaniaBeta2Rom> rom_;
    std::unique_ptr<importer::SourceAdapter> writer_;
};

std::shared_ptr<const Bytes> verified(Bytes bytes) {
    const auto* info = game_info(HULKAMANIA_BETA2_GAME);
    if (bytes.size() != info->exact_size || sha256_hex(bytes) != info->sha256) return {};
    return std::make_shared<const Bytes>(std::move(bytes));
}
}  // namespace

std::unique_ptr<importer::SourceAdapter> importer::hulkamania_beta2_source(Roms& roms, const fs::path& importer_data) {
    auto image = roms.rom(HULKAMANIA_BETA2_GAME);
    if (!image) return {};
    return std::make_unique<HulkamaniaSource>(roms, importer_data, std::move(image));
}

std::unique_ptr<importer::SourceAdapter> importer::hulkamania_beta2_source_file(Roms& roms, const fs::path& importer_data,
                                                                             const fs::path& rom_file) {
    Bytes bytes = read_rom_file(rom_file);
    if (bytes.empty()) fail("Seçilen dosya bir N64 ROM'u olarak okunamadı.");
    auto image = verified(std::move(bytes));
    if (!image) fail("Seçilen dosya doğrulanmış Hulkamania 64 - Beta 2 Release ROM'u değil (boyut veya SHA-256 eşleşmiyor).");
    return std::make_unique<HulkamaniaSource>(roms, importer_data, std::move(image));
}

std::shared_ptr<const Bytes> importer::hulkamania_beta2_image(Roms& roms, const fs::path& rom_file) {
    if (rom_file.empty()) return roms.rom(HULKAMANIA_BETA2_GAME);
    return verified(read_rom_file(rom_file));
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

// ri_cli hulkamania-pilot <roms folder> <importer data> <slot> <new output folder>: converts one wrestler into a fresh
// test folder with the same writer the importer uses. The folder is never installed into a game.
int hulkamania_pilot_command(const fs::path& roms_dir, const fs::path& importer_data, int slot, const fs::path& out,
                             bool legacy) {
    Roms roms(roms_dir);
    auto image = roms.rom(HULKAMANIA_BETA2_GAME);
    if (!image) fail("No Hulkamania 64 - Beta 2 Release ROM was found in the ROM folder.");
    HulkamaniaBeta2Rom rom(*image);
    const WmRecord* record = nullptr;
    for (const auto& r : rom.roster()) if (r.k == slot && installable(rom.role(r))) record = &r;
    if (!record) fail("Roster slot %d is not a named Hulkamania wrestler.", slot);
    if (const char* note = blocked_note(record->id)) fail("Roster slot %d is not convertible: %s", slot, note);
    const fs::path target = fs::absolute(out).lexically_normal();
    if (fs::exists(target)) fail("Choose a new output folder.");
    fs::create_directory(target);
    auto writer = importer::hulkamania_beta2_writer(roms, importer_data, image, legacy);
    const ojson report = writer->write(rom.id(*record), target, importer::PolishProfile::original);
    printf("%s: %s. See %s.\n", rom.id(*record).c_str(), report.value("status", "").c_str(),
           (target / "conversion.json").string().c_str());
    return 0;
}

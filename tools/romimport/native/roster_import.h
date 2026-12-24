#pragma once

#include "ri_json.h"
#include "ri_roms.h"
#include "ri_saturdaynight.h"
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace importer {

enum class PolishProfile { original, enhanced };
const char* profile_name(PolishProfile profile);
constexpr unsigned move_fixes(PolishProfile profile) {
    return ri::SN_ALL_FIXES | ri::WM_HACK_POLISH_V2 |
        (profile == PolishProfile::enhanced ? unsigned(ri::WM_HACK_ENHANCED) : 0u);
}

struct ImportProfiles {
    PolishProfile saturday = PolishProfile::original;
    PolishProfile monday = PolishProfile::original;
    PolishProfile ecw = PolishProfile::original;
};

struct PolishOptions {
    std::optional<PolishProfile> saturday = PolishProfile::original;
    std::optional<PolishProfile> monday;
};

// Compatibility values shown in the catalog. "supported": the adapter writes a complete wrestler folder;
// "partial": it writes one and reports what it could not convert; "unsupported": nothing is written for it.
struct Wrestler {
    std::string id, name, short_name, role, source;
    bool installed = false;
    // Catalog details (empty or defaults for the earlier adapters, which convert every listed wrestler).
    std::string source_id;                 // the record's game ID, e.g. 0x0002
    int slot = -1;                         // source roster index
    int attires = 0;                       // distinct source costumes (0: not reported)
    std::string compatibility = "supported";
    std::string note;                      // why an entry is partial or unsupported
    bool importable = true;
    std::vector<std::string> variants;     // same displayed name in another source or installed folder
};

struct Arena {
    std::string id, name, source, source_id;
    std::string compatibility = "unsupported";   // full, geometry_texture, texture_only, partial, unsupported
    std::string note;
    std::vector<std::string> components;          // what the source tables reference, and their state
    bool importable = false;
    bool installed = false;
};

struct Scan {
    std::vector<Wrestler> wrestlers;
    std::vector<Arena> arenas;
    std::vector<std::string> sources;
    bool ready = false;
    std::string message;
};

// Each adapter owns its fingerprint checks, asset layout and conversion session.
// The installation code handles IDs, atomic publication, progress and select pages.
class SourceAdapter {
public:
    virtual ~SourceAdapter() = default;
    virtual const char* title() const = 0;
    virtual const char* page_name() const = 0;
    virtual const char* collection_name() const { return page_name(); }
    virtual std::string directory(const Wrestler& wrestler) const { return wrestler.id; }
    virtual std::vector<Wrestler> wrestlers() const = 0;
    virtual ri::ojson write(const std::string& id, const ri::fs::path& stage, PolishProfile profile) = 0;
    virtual std::vector<Arena> arenas() const { return {}; }
    // Sources added for the selective importer never take part in "import everything" runs.
    virtual bool explicit_selection_only() const { return false; }
    // Fingerprint and structural profile for reports (empty when the adapter has none).
    virtual ri::ojson profile() const { return ri::ojson::object(); }
};

std::unique_ptr<SourceAdapter> saturday_night_source(ri::Roms& roms, const ri::fs::path& importer_data);
std::unique_ptr<SourceAdapter> monday_night_raw_source(ri::Roms& roms, const ri::fs::path& importer_data);
std::unique_ptr<SourceAdapter> ecw_house_party_source(ri::Roms& roms, const ri::fs::path& importer_data);
// Hulkamania 64 - Beta 2: from the game's roms folder, or from a ROM file the player chose elsewhere.
std::unique_ptr<SourceAdapter> hulkamania_beta2_source(ri::Roms& roms, const ri::fs::path& importer_data);
// The verified Hulkamania 64 Beta 2 ROM: rom_file if given (null if it is not that ROM), else the roms folder's.
std::shared_ptr<const ri::Bytes> hulkamania_beta2_image(ri::Roms& roms, const ri::fs::path& rom_file = {});
std::unique_ptr<SourceAdapter> hulkamania_beta2_source_file(ri::Roms& roms, const ri::fs::path& importer_data,
                                                            const ri::fs::path& rom_file);
// The wrestler writer behind the Hulkamania catalog (saturday_night_model.cpp).
std::unique_ptr<SourceAdapter> hulkamania_beta2_writer(ri::Roms& roms, const ri::fs::path& importer_data,
                                                       std::shared_ptr<const ri::Bytes> image, bool legacy = false);

// extra_rom: an optional source ROM outside the game's roms folder (only versioned selective adapters accept one).
Scan scan_game(const ri::fs::path& game, const ri::fs::path& extra_rom = {});
using Progress = std::function<bool(size_t done, size_t total, const ri::ojson& result)>;
// An empty selection imports every wrestler of the earlier adapters, never those of explicit-selection sources.
ri::ojson import_game(const ri::fs::path& game, const std::vector<std::string>& selected, const Progress& progress = {},
                     bool update_pages = true, const ImportProfiles& profiles = {},
                     const std::vector<std::string>& arenas = {}, const ri::fs::path& extra_rom = {});

// Dry run for the review dialog: what the selection would add, keep, skip or refuse. Reads only.
ri::ojson review_import(const ri::fs::path& game, const Scan& scan, const std::vector<std::string>& wrestlers,
                        const std::vector<std::string>& arenas);
// Writes <game>/import-reports/<stamp>.json and a readable .txt summary; returns the .txt path.
ri::fs::path save_import_report(const ri::fs::path& game, const ri::ojson& batch);
// Name key used for variant detection: letters and digits only, upper case.
std::string variant_key(const std::string& name);

struct PolishFiles;
struct PolishPreview {
    ri::ojson report;
    std::shared_ptr<const PolishFiles> files;
};
PolishPreview preview_roster_polish(const ri::fs::path& game, const PolishOptions& options = {});
PolishPreview preview_polish_rollback(const ri::fs::path& game);
ri::ojson apply_roster_polish(const PolishPreview& preview);
// Hulkamania 64 Beta 2: bring wrestlers installed by earlier importer builds up to the current conversion (skin, hair and
// face fields, portraits, taunts). ids: the permanent IDs to repair (empty: every installed one). Each file and field is
// compared three ways -- as installed, as the earlier build wrote it (regenerated), as this build writes it -- and only
// what still holds the earlier build's value is changed; a player's edit is a conflict, kept unless overwrite is set.
// Applied with apply_roster_polish (a backup journal; "Son rötuşu geri al" restores it).
// (2.0.1) progress: called before each phase of each wrestler ({"phase", "id", "name", "done", "total"}); returning false
// stops the preview, which has written nothing. fixture: tests only -- the regenerated outputs are read from
// <fixture>/<id>/new and /old instead of converting from the ROM, so Windows CI can run the whole path without ROM data.
struct RepairHooks {
    std::function<bool(const ri::ojson&)> progress;
    ri::fs::path fixture;
};
PolishPreview preview_hulkamania_repair(const ri::fs::path& game, const std::vector<std::string>& ids = {},
                                        bool overwrite_conflicts = false, const ri::fs::path& rom_file = {},
                                        const RepairHooks& hooks = {});

} // namespace importer

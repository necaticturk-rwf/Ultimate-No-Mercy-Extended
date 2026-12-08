#pragma once

#include "ri_json.h"
#include "ri_roms.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace importer {

struct Wrestler {
    std::string id, name, short_name, role, source;
    bool installed = false;
};

struct Scan {
    std::vector<Wrestler> wrestlers;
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
    virtual ri::ojson write(const std::string& id, const ri::fs::path& stage) = 0;
};

std::unique_ptr<SourceAdapter> saturday_night_source(ri::Roms& roms, const ri::fs::path& importer_data);
std::unique_ptr<SourceAdapter> monday_night_raw_source(ri::Roms& roms, const ri::fs::path& importer_data);

Scan scan_game(const ri::fs::path& game);
using Progress = std::function<bool(size_t done, size_t total, const ri::ojson& result)>;
ri::ojson import_game(const ri::fs::path& game, const std::vector<std::string>& selected, const Progress& progress = {},
                     bool update_pages = true);

struct PolishFiles;
struct PolishPreview {
    ri::ojson report;
    std::shared_ptr<const PolishFiles> files;
};
PolishPreview preview_saturday_night_polish(const ri::fs::path& game);
ri::ojson apply_saturday_night_polish(const PolishPreview& preview);

} // namespace importer

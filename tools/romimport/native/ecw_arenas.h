#pragma once
#include "ri_json.h"
#include "ri_roms.h"
#include <set>

namespace importer::arenas {
struct Venue {
    int slot, base;
    std::string id, name;
    bool installed = false, conflict = false;
    std::map<std::string, ri::Bytes> files;
    ri::Bytes preview; // RGBA, 192 x 144
    ri::ojson details;
    uint64_t size() const;
};
struct Catalog {
    ri::fs::path root;
    std::vector<Venue> rows;
    std::string pack, warning;
};
using Selection = std::set<std::string>;

// Scan and review never change the installation. A missing base can still be previewed.
Catalog scan(const ri::fs::path &game, const ri::fs::path &source = {});
void verify_pack(const Catalog &catalog);
void check_inventory(Catalog &catalog);
ri::ojson review(const Catalog &catalog, const Selection &selected);
ri::ojson install(const Catalog &catalog, const Selection &selected);
ri::ojson undo(const ri::fs::path &game);
ri::fs::path last_report(const ri::fs::path &game);
} // namespace importer::arenas

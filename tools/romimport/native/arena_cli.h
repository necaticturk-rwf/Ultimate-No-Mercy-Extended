#pragma once
#include "ecw_arenas.h"

namespace importer::arenas {
// Developer driver. Never infer "all" from an empty selection.
inline int command(int argc, char **argv) {
    if (argc < 3)
        return 2;
    const std::string op = argv[1];
    if (op == "arena-undo" && argc == 4 && std::string_view(argv[3]) == "--confirm") {
        puts(undo(argv[2]).dump().c_str());
        return 0;
    }
    if (op != "arena-scan" && op != "arena-import")
        return 2;
    Selection ids;
    ri::fs::path file;
    bool all = false, confirm = false;
    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--rom" && i + 1 < argc)
            file = argv[++i];
        else if (arg == "--all")
            all = true;
        else if (arg == "--confirm")
            confirm = true;
        else if (arg.starts_with("ecw_house_party_sk_v1_2_arena_"))
            ids.insert(arg);
        else
            return 2;
    }
    if (all && !ids.empty())
        return 2;
    auto c = scan(argv[2], file);
    if (all)
        for (auto &v : c.rows)
            if (!v.installed && !v.conflict)
                ids.insert(v.id);
    if (op == "arena-import") {
        if (!confirm || (!all && ids.empty()) || !c.warning.empty())
            return 2;
        if (!ids.empty()) {
            puts(install(c, ids).dump(2).c_str());
            return 0;
        }
    }
    puts(review(c, ids).dump(2).c_str());
    return c.warning.empty() ? 0 : 1;
}
} // namespace importer::arenas

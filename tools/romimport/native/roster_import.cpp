#define NOMINMAX
#include <windows.h>

#include "roster_import.h"
#include "importer_install.h"
#include "ecw_house_party_rom.h"
#include "hulkamania_rom.h"
#include "monday_night_raw_rom.h"
#include "ri_place.h"
#include "ri_saturdaynight.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <set>

namespace importer {
namespace {
using namespace ri;
using Adapters = std::vector<std::unique_ptr<SourceAdapter>>;
constexpr size_t MAX_PAGES_FILE = 4 << 20;

std::string utf8(const fs::path& path) {
    const auto text = path.generic_u8string();
    return { text.begin(), text.end() };
}

std::string stamp() {
    return std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) +
        "-" + std::to_string(GetCurrentProcessId());
}

Adapters find_sources(Roms& roms, const fs::path& importer_data, const fs::path& extra_rom = {}) {
    using Factory = std::unique_ptr<SourceAdapter> (*)(Roms&, const fs::path&);
    constexpr Factory registry[] = { saturday_night_source, monday_night_raw_source, ecw_house_party_source };
    Adapters active;
    for (const auto& make : registry)
        if (auto source = make(roms, importer_data)) active.push_back(std::move(source));
    // A ROM chosen outside the roms folder replaces the folder's copy of the same versioned source.
    if (!extra_rom.empty()) active.push_back(hulkamania_beta2_source_file(roms, importer_data, extra_rom));
    else if (auto source = hulkamania_beta2_source(roms, importer_data)) active.push_back(std::move(source));
    return active;
}

using detail::installation;
using detail::InstallationLock;

struct DiskRoster {
    Taken ids;
    std::map<std::string, std::set<std::string>> groups;
    std::map<std::string, std::string> names;     // id -> displayed name (folders made from wrestler.json)
    size_t nonstock = 0;
};

DiskRoster read_roster(const fs::path& root) {
    DiskRoster roster;
    if (!fs::is_directory(root)) return roster;
    for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) {
        if (!it->is_directory()) continue;
        const auto leaf = utf8(it->path().filename());
        if (leaf.starts_with("_") || leaf.starts_with(".")) {
            it.disable_recursion_pending();
            continue;
        }
        Bytes bytes;
        if (!read_file_if(it->path() / "wrestler.json", bytes, MAX_PAGES_FILE)) continue;
        auto row = ojson::parse(std::string(bytes.begin(), bytes.end()), nullptr, false);
        if (!row.is_object() || (!row.contains("based_on") && !row.contains("builtin"))) continue;
        std::string id = leaf;
        if (row.contains("id") && row["id"].is_string() && !row["id"].get_ref<const std::string&>().empty())
            id = row["id"].get<std::string>();
        if (row.contains("id") && row["id"].is_number_integer()) {
            const auto number = row["id"].get<int64_t>();
            if (number > 0 && number < 0x1000) id = strf("0x%04X", unsigned(number));
        }
        roster.ids.reserve(id);
        if (row.contains("based_on")) ++roster.nonstock;
        if (row.contains("name") && row["name"].is_string()) roster.names[id] = row["name"].get<std::string>();
        // The stock reader applies source metadata from a player's override, while keeping identity in wrestler.json.
        if (read_file_if(it->path() / "wrestler.override.json", bytes, MAX_PAGES_FILE)) {
            const auto edit = ojson::parse(std::string(bytes.begin(), bytes.end()), nullptr, false);
            if (edit.is_object()) row.merge_patch(edit);
        }
        if (row.contains("source") && row["source"].is_object()) {
            const auto& source = row["source"];
            if (source.contains("game") && source["game"].is_string())
                roster.groups[id_key(source["game"].get_ref<const std::string&>())].insert(id_key(id));
        }
    }
    return roster;
}

size_t stock_numbers(const fs::path& game) {
    Bytes bytes;
    if (!read_file_if(game / "stories" / "_roster.json", bytes, MAX_PAGES_FILE))
        fail("Sayısal kadro kapasitesi denetlenemedi. Oyun klasöründeki stories/_roster.json dosyası eksik.");
    const auto stock = ojson::parse(std::string(bytes.begin(), bytes.end()), nullptr, false);
    if (!stock.is_object()) fail("Sayısal kadro kapasitesi denetlenemedi. Oyun kadro dosyası okunamadı.");
    std::set<int> used;
    for (auto it = stock.begin(); it != stock.end(); ++it) {
        if (it.key().starts_with("@") && !it.key().starts_with("@ID:")) continue;
        if (!it.value().is_number_integer()) continue;
        const auto id = it.value().get<int64_t>();
        if (id > 0 && id < 0x700 && (id & 0xFF)) used.insert(int(id));
    }
    return used.size();
}

// Upper bound before the stock game folds families or hides entries. Explicit duplicate references
// and source groups already placed earlier need one seat only.
size_t expanded_pages(const ojson& pages, const DiskRoster& roster) {
    std::set<std::string> seen;
    size_t total = 0;
    for (const auto& page : pages) {
        if (!page.is_object() || !page.contains("wrestlers") || !page["wrestlers"].is_array()) continue;
        const size_t before = seen.size();
        for (const auto& row : page["wrestlers"]) {
            if (row.is_object() && row.contains("game") && row["game"].is_string()) {
                const auto group = roster.groups.find(id_key(row["game"].get_ref<const std::string&>()));
                if (group != roster.groups.end()) seen.insert(group->second.begin(), group->second.end());
            } else if (row.is_string()) {
                seen.insert(id_key(row.get_ref<const std::string&>()));
            } else if (row.is_number_integer()) {
                const auto number = row.get<int64_t>();
                if (number > 0 && number < 0x1000) seen.insert(id_key(strf("0x%04X", unsigned(number))));
            } else if (row.is_object()) {
                if (row.contains("id") && row["id"].is_string()) seen.insert(id_key(row["id"].get_ref<const std::string&>()));
                else if (row.contains("game_number")) seen.insert(row["game_number"].dump());
            }
        }
        total += (seen.size() - before + 8) / 9;
    }
    return total;
}

// Arena folders that record which source arena they were made from (arena.json "id" or "source"."id").
std::set<std::string> read_arena_ids(const fs::path& root) {
    std::set<std::string> ids;
    if (!fs::is_directory(root)) return ids;
    for (const auto& entry : fs::directory_iterator(root)) {
        if (!entry.is_directory()) continue;
        Bytes bytes;
        if (!read_file_if(entry.path() / "arena.json", bytes, MAX_PAGES_FILE)) continue;
        const auto row = ojson::parse(std::string(bytes.begin(), bytes.end()), nullptr, false, true);
        if (!row.is_object()) continue;
        if (row.contains("id") && row["id"].is_string()) ids.insert(row["id"].get<std::string>());
        if (row.contains("source") && row["source"].is_object() && row["source"].contains("id") && row["source"]["id"].is_string())
            ids.insert(row["source"]["id"].get<std::string>());
    }
    return ids;
}

uintmax_t folder_bytes(const fs::path& folder, size_t& files) {
    uintmax_t total = 0;
    std::error_code error;
    for (auto it = fs::recursive_directory_iterator(folder, error); !error && it != fs::recursive_directory_iterator();
         it.increment(error)) {
        if (it->is_regular_file(error)) { total += it->file_size(error); ++files; }
        if (files > 20000) break;
    }
    return total;
}

class StagedFolder {
public:
    explicit StagedFolder(const fs::path& parent) : path_(parent / ("_unm-import-" + stamp())) {
        if (!fs::create_directory(path_)) fail("Could not create a fresh staging directory.");
    }
    ~StagedFolder() {
        std::error_code ignored;
        if (!path_.empty()) fs::remove_all(path_, ignored);
    }
    void publish(const fs::path& output) {
        if (!MoveFileExW(path_.c_str(), output.c_str(), MOVEFILE_WRITE_THROUGH))
            fail("The destination could not be created without overwriting it (Windows error %lu).", GetLastError());
        path_.clear();
    }
    const fs::path& path() const { return path_; }
    StagedFolder(const StagedFolder&) = delete;
    StagedFolder& operator=(const StagedFolder&) = delete;
private:
    fs::path path_;
};

// The game accepts comments in its JSON. Find the end of the root page array
// so we can insert entries while keeping existing formatting and comments.
size_t page_array_end(std::string_view text) {
    const auto skip = [&](size_t& at) {
        while (at < text.size()) {
            if (std::isspace(static_cast<unsigned char>(text[at]))) { ++at; continue; }
            if (text.substr(at, 2) == "//") {
                at = text.find_first_of("\r\n", at + 2);
                continue;
            }
            if (text.substr(at, 2) == "/*") {
                const auto end = text.find("*/", at + 2);
                if (end == std::string_view::npos) fail("The select page file contains an unclosed comment.");
                at = end + 2;
                continue;
            }
            break;
        }
    };
    int depth = 0, page_depth = 0;
    size_t close = std::string_view::npos;
    for (size_t i = 0; i < text.size(); ) {
        skip(i);
        if (i >= text.size()) break;
        const char ch = text[i++];
        if (ch == '"') {
            const size_t begin = i - 1;
            for (; text[i] != '"'; ++i)
                if (text[i] == '\\') ++i;
            ++i;
            if (depth != 1) continue;
            size_t next = i;
            skip(next);
            if (next >= text.size() || text[next] != ':' ||
                ojson::parse(std::string(text.substr(begin, i - begin))) != "pages") continue;
            ++next;
            skip(next);
            if (next >= text.size() || text[next] != '[' || close != std::string_view::npos)
                fail("The select page list is ambiguous.");
            page_depth = depth + 1;
        } else if (ch == '[' || ch == '{') {
            ++depth;
        } else if (ch == ']' || ch == '}') {
            if (ch == ']' && depth == page_depth) { close = i - 1; page_depth = 0; }
            --depth;
        }
    }
    if (close == std::string_view::npos) fail("Could not locate the root select page array.");
    return close;
}

ojson add_select_pages(const fs::path& game, const std::set<std::pair<std::string, std::string>>& groups,
                       const DiskRoster& roster) {
    const fs::path path = game / "select_pages.json";
    const bool existed = fs::exists(path);
    Bytes input;
    if (!read_file_if(existed ? path : game / "defaults" / "select_pages.json", input, MAX_PAGES_FILE))
        fail("The existing select pages or stock defaults could not be read.");
    const std::string original(input.begin(), input.end());
    auto config = ojson::parse(original, nullptr, true, true);
    if (!config.is_object() || !config.contains("pages") || !config["pages"].is_array())
        fail("The existing select_pages.json has no page list.");
    auto& pages = config["pages"];
    ojson additions = ojson::array();
    for (const auto& [title, name] : groups) {
        bool found = false;
        for (const auto& page : pages) {
            if (!page.is_object() || !page.contains("wrestlers") || !page["wrestlers"].is_array()) continue;
            for (const auto& entry : page["wrestlers"]) {
                if (entry.is_object() && entry.contains("game") && entry["game"].is_string() &&
                    id_key(entry["game"].get<std::string>()) == id_key(title)) found = true;
            }
        }
        if (found) continue;
        // The stock game splits a source-game selector into nine-entry pages and handles
        // manually placed individual IDs first when they precede this page.
        additions.push_back({ { "name", name }, { "wrestlers", ojson::array({ { {"game", title} } }) } });
    }
    auto projected = pages;
    for (const auto& page : additions) projected.push_back(page);
    const auto expanded = expanded_pages(projected, roster);
    ojson result = { { "status", additions.empty() ? "existing" : "updated" },
        { "expanded_pages_upper_bound", expanded }, { "stock_page_limit", 32 } };
    if (expanded > 32) {
        result["status"] = "capacity_warning";
        const bool hide = config.contains("unlisted") && config["unlisted"].is_string() &&
            id_key(config["unlisted"].get_ref<const std::string&>()) == "hide";
        result["overflow"] = hide ? "unlisted_hide" : "unlisted_more_pages";
        result["message"] = strf("Kadro kuralları %zu adlandırılmış sayfaya kadar yer isteyebilir. "
            "Stok EXE ilk 32 adlandırılmış sayfayı hazırlar. %s", expanded,
            hide ? "Mevcut hide ayarı taşan karakterleri gizleyebilir." :
                   "Ayrı gruba sığmayan karakterler MORE sayfalarına geçebilir.");
    }
    if (additions.empty()) return result;
    std::string insert;
    for (const auto& page : additions) {
        if (!pages.empty()) insert += ",";
        insert += "\n    " + page.dump();
        pages.push_back(page);
    }
    insert += "\n  ";
    std::string updated = original;
    updated.insert(page_array_end(original), insert);
    if (ojson::parse(updated, nullptr, true, true) != config) fail("The select page edit could not be verified.");
    const std::string version = stamp();
    const fs::path stage = game / ("_unm-pages-" + version + ".tmp");
    const fs::path backup = game / ("select_pages.json.backup-" + version);
    try {
        write_new_file(stage, updated);
        if (existed) {
            Bytes current;
            if (!read_file_if(path, current, MAX_PAGES_FILE) || input != current)
                fail("Select pages changed during import. Re-run the importer after saving your edits.");
            if (fs::exists(backup)) fail("The select pages backup name is already in use.");
            if (!ReplaceFileW(path.c_str(), stage.c_str(), backup.c_str(), 0, nullptr, nullptr)) {
                const DWORD error = GetLastError();
                if (error == ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 &&
                    !MoveFileExW(backup.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH))
                    fail("Select pages could not be restored. The previous file is saved at %s.", utf8(backup).c_str());
                fail("Select pages could not be replaced with a backup (Windows error %lu).", error);
            }
        } else if (!MoveFileExW(stage.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH)) {
            fail("Select pages could not be created (Windows error %lu).", GetLastError());
        }
    } catch (...) {
        std::error_code ignored;
        fs::remove(stage, ignored);
        throw;
    }
    if (existed) result["backup"] = utf8(backup.filename());
    result["configuration_written"] = true;
    return result;
}

bool partial(const ojson& report) {
    const auto& moves = report.at("moveset");
    const auto& media = report.at("assets");
    return !moves.at("unconverted").empty() || !moves.at("target_roundtrip_adjustments").empty() ||
        !moves.at("unmapped_nonzero_source_abilities").empty() ||
        media.at("music_status") == "failed" || media.at("video_status") == "failed" ||
        media.at("video_status") == "source_clip_pending";
}
} // namespace

std::string variant_key(const std::string& name) {
    std::string key;
    for (unsigned char c : name) {
        if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) key += char(c);
    }
    return key;
}

Scan scan_game(const ri::fs::path& game, const ri::fs::path& extra_rom) {
    Scan result;
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data, extra_rom);
    const auto disk = read_roster(root / "wrestlers");
    const auto arena_ids = read_arena_ids(root / "arenas");
    for (const auto& adapter : adapters) {
        result.sources.push_back(adapter->title());
        for (auto& wrestler : adapter->wrestlers()) {
            wrestler.installed = disk.ids.holds(wrestler.id);
            result.wrestlers.push_back(std::move(wrestler));
        }
        for (auto& arena : adapter->arenas()) {
            arena.installed = arena_ids.count(arena.id) > 0;
            result.arenas.push_back(std::move(arena));
        }
    }
    // Same displayed name in another source or in an installed folder with a different ID: shown, never merged.
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> by_name;   // key -> (id, label)
    for (const auto& wrestler : result.wrestlers)
        by_name[variant_key(wrestler.name)].push_back({ wrestler.id, wrestler.name + " - " + wrestler.source });
    for (const auto& [id, name] : disk.names)
        by_name[variant_key(name)].push_back({ id, name + " - kurulu klasör" });
    for (auto& wrestler : result.wrestlers) {
        const auto key = variant_key(wrestler.name);
        if (key.empty()) continue;
        std::set<std::string> seen;
        for (const auto& [id, text] : by_name[key])
            if (id_key(id) != id_key(wrestler.id) && seen.insert(text).second && wrestler.variants.size() < 6)
                wrestler.variants.push_back(text);
    }
    if (result.wrestlers.empty()) {
        if (roms.has_unsupported_version(HULKAMANIA_BETA2_GAME))
            result.message = "Hulkamania 64 ROM bulundu. Katalog için doğrulanmış Beta 2 Release parmak izi gerekiyor.";
        else if (roms.has_unsupported_version(ECW_HOUSE_PARTY_GAME))
            result.message = "ECW House Party SK ROM bulundu. Aktarım için doğrulanmış USA v1.2 parmak izi gerekiyor.";
        else if (roms.has_unsupported_version(MONDAY_NIGHT_RAW_GAME))
            result.message = "Monday Night Raw ROM bulundu, ancak parmak izi desteklenen tam 1.1 sürümüyle eşleşmiyor.";
        else if (roms.has_unsupported_version(SATURDAY_NIGHT_GAME))
            result.message = "Saturday Night ROM bulundu, ancak parmak izi desteklenen tam USA v1.0 sürümüyle eşleşmiyor.";
        else
            result.message = "Oyun klasörünün roms dizininde desteklenen kaynak ROM bulunamadı.";
    } else if (!roms.rom("nomercy")) {
        result.message = "Add an authorized copy of WWF No Mercy USA Rev 1 to this game's roms directory.";
    } else if (std::none_of(result.wrestlers.begin(), result.wrestlers.end(), [](const Wrestler& w) { return w.importable; })) {
        result.ready = true;
        result.message = "Katalog hazır. Listelenen içerikler şu an yalnızca incelenebilir; aktarılabilir içerik yok.";
    } else if (!fs::is_regular_file(data / "loadmaps" / "van_sel.json")) {
        result.message = "This installation is missing the stock 0.87.0 Select load map.";
    } else {
        result.ready = true;
        result.message = "Select the wrestlers to import.";
    }
    return result;
}

ri::ojson import_game(const ri::fs::path& game, const std::vector<std::string>& selected, const Progress& progress,
                     bool update_pages, const ImportProfiles& profiles, const std::vector<std::string>& selected_arenas,
                     const ri::fs::path& extra_rom) {
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    InstallationLock lock(root);
    detail::check_game_closed(root);
    detail::check_no_pending_polish(root);
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data, extra_rom);
    if (adapters.empty())
        fail("Tam ECW House Party SK v1.2, Monday Night Raw 1.1, Saturday Night USA v1.0 veya Hulkamania 64 Beta 2 ROM'u gerekli.");
    if (!roms.rom("nomercy") || !fs::is_regular_file(data / "loadmaps" / "van_sel.json"))
        fail("The stock 0.87.0 load map and No Mercy USA Rev 1 ROM are required.");
    const fs::path root_wrestlers = root / "wrestlers";
    auto disk = read_roster(root_wrestlers);
    struct Job { SourceAdapter* adapter; Wrestler wrestler; };
    std::vector<Job> jobs;
    std::set<std::string> wanted(selected.begin(), selected.end());
    // Selective sources need the player's explicit choice: an empty selection never reaches them.
    const bool bulk = selected.empty() && selected_arenas.empty();
    for (const auto& adapter : adapters)
        for (const auto& wrestler : adapter->wrestlers())
            if ((bulk && !adapter->explicit_selection_only()) || wanted.erase(wrestler.id))
                jobs.push_back({ adapter.get(), wrestler });
    if (!wanted.empty()) fail("The selection contains an unknown wrestler ID.");
    struct ArenaJob { SourceAdapter* adapter; Arena arena; };
    std::vector<ArenaJob> arena_jobs;
    std::set<std::string> wanted_arenas(selected_arenas.begin(), selected_arenas.end());
    for (const auto& adapter : adapters)
        for (const auto& arena : adapter->arenas())
            if (wanted_arenas.erase(arena.id)) arena_jobs.push_back({ adapter.get(), arena });
    if (!wanted_arenas.empty()) fail("The selection contains an unknown arena ID.");
    const bool expanded_roster_job = std::any_of(jobs.begin(), jobs.end(), [&](const Job& job) {
        return job.wrestler.importable && job.wrestler.source != SATURDAY_NIGHT_TITLE && !disk.ids.holds(job.wrestler.id);
    });
    constexpr size_t NUMBER_CAPACITY = 7 * 255;
    size_t available_numbers = NUMBER_CAPACITY;
    if (expanded_roster_job) {
        const size_t used = stock_numbers(root) + disk.nonstock;
        available_numbers = NUMBER_CAPACITY - std::min(used, NUMBER_CAPACITY);
    }

    ojson results = ojson::array();
    std::set<std::pair<std::string, std::string>> pages;
    size_t done = 0;
    bool cancelled = false, imported_saturday_night = false, selected_monday = false, imported_ecw = false;
    for (const auto& [adapter, wrestler] : jobs) {
        ojson result = { { "id", wrestler.id }, { "name", wrestler.name }, { "role", wrestler.role },
            { "source", wrestler.source } };
        if (!wrestler.source_id.empty()) result["source_id"] = wrestler.source_id;
        try {
            if (disk.ids.holds(wrestler.id)) {
                result["status"] = "existing";
                result["message"] = "Existing wrestler kept.";
            } else if (!wrestler.importable) {
                // Nothing is written for an entry the adapter cannot convert completely.
                result["status"] = "unsupported";
                result["compatibility"] = wrestler.compatibility;
                result["message"] = wrestler.note;
                results.push_back(result);
                ++done;
                if (progress && !progress(done, jobs.size() + arena_jobs.size(), result)) {
                    cancelled = done < jobs.size() + arena_jobs.size();
                    break;
                }
                continue;
            } else {
                // Store each adapter in its own collection. The source ID, not the directory name,
                // supplies the permanent identity used by the game and by subsequent imports.
                if (!available_numbers) fail("Stok oyunun 12 bitlik güreşçi kimlik kapasitesinde boş yer kalmadı.");
                const fs::path collection = root_wrestlers / "Other" / adapter->collection_name();
                const fs::path output = collection / adapter->directory(wrestler);
                if (fs::exists(output)) fail("That folder is already occupied by another wrestler.");
                fs::create_directories(collection);
                StagedFolder stage(collection);
                auto profile = profiles.monday;
                if (wrestler.source == SATURDAY_NIGHT_TITLE) profile = profiles.saturday;
                if (wrestler.source == ECW_HOUSE_PARTY_TITLE) profile = profiles.ecw;
                // Hulkamania has one verified move profile.
                if (wrestler.source == HULKAMANIA_BETA2_TITLE) profile = PolishProfile::original;
                const auto report = adapter->write(wrestler.id, stage.path(), profile);
                stage.publish(output);
                if (wrestler.source == SATURDAY_NIGHT_TITLE) imported_saturday_night = true;
                if (wrestler.source == ECW_HOUSE_PARTY_TITLE) imported_ecw = true;
                disk.ids.reserve(wrestler.id);
                --available_numbers;
                result["status"] = partial(report) ? "partial" : "success";
                result["message"] = "Wrestler folder created.";
                result["report"] = utf8((output / "conversion.json").lexically_relative(root));
                result["details"] = report;
            }
            if (wrestler.source == MONDAY_NIGHT_RAW_TITLE) selected_monday = true;
            pages.emplace(adapter->title(), adapter->page_name());
        } catch (const std::exception& e) {
            result["status"] = "failed";
            result["message"] = e.what();
        }
        results.push_back(result);
        ++done;
        if (progress && !progress(done, jobs.size() + arena_jobs.size(), result)) {
            cancelled = done < jobs.size() + arena_jobs.size();
            break;
        }
    }
    ojson arena_results = ojson::array();
    for (const auto& [adapter, arena] : arena_jobs) {
        if (cancelled) break;
        ojson result = { { "id", arena.id }, { "name", arena.name }, { "source", arena.source },
                         { "source_id", arena.source_id }, { "kind", "arena" }, { "compatibility", arena.compatibility } };
        if (arena.installed) {
            result["status"] = "existing";
            result["message"] = "Existing arena kept.";
        } else {
            // No arena converter is enabled yet: report the entry, write nothing.
            result["status"] = "unsupported";
            result["message"] = arena.note;
        }
        arena_results.push_back(result);
        ++done;
        if (progress && !progress(done, jobs.size() + arena_jobs.size(), result)) {
            cancelled = done < jobs.size() + arena_jobs.size();
            break;
        }
    }
    const auto rescan = read_roster(root_wrestlers);
    for (auto& row : results) {
        if (row["status"] == "failed" || row["status"] == "unsupported") continue;
        row["disk_verified"] = rescan.ids.holds(row["id"].get_ref<const std::string&>());
        if (row["disk_verified"] == false) {
            row["status"] = "failed";
            row["message"] = "Yayımlanan karakter kimliği disk yeniden taramasında bulunamadı.";
        }
    }
    ojson page_result = { { "status", "skipped" } };
    if (update_pages && !pages.empty()) {
        try { page_result = add_select_pages(root, pages, rescan); }
        catch (const std::exception& e) { page_result = { { "status", "failed" }, { "message", e.what() } }; }
    }
    ojson rivalry = {{"status", "skipped"}};
    if (imported_saturday_night) {
        try { rivalry = detail::add_saturday_night_rivals(root, roms); }
        catch (const std::exception& e) { rivalry = {{"status", "failed"}, {"message", e.what()}}; }
    }
    if (selected_monday) {
        try { rivalry["monday_night_raw"] = detail::add_monday_night_raw_rivals(root, roms); }
        catch (const std::exception& e) { rivalry["monday_night_raw"] = {{"status", "failed"}, {"message", e.what()}}; }
    }
    if (imported_ecw) {
        try { rivalry["ecw_house_party"] = detail::add_ecw_house_party_rivals(root, roms); }
        catch (const std::exception& e) { rivalry["ecw_house_party"] = {{"status", "failed"}, {"message", e.what()}}; }
    }
    ojson sources = ojson::array();
    std::set<const SourceAdapter*> used;
    for (const auto& job : jobs) used.insert(job.adapter);
    for (const auto& job : arena_jobs) used.insert(job.adapter);
    for (const auto* adapter : used) {
        auto profile = adapter->profile();
        sources.push_back({ { "title", adapter->title() }, { "profile", profile } });
    }
    size_t converted = 0;
    for (const auto& row : results) {
        const auto status = row.value("status", "");
        if (status == "success" || status == "partial") ++converted;
    }
    const char* test_status = converted
        ? "conversion verified by the importer's own checks; in-game behaviour not tested by this run"
        : "nothing was converted or installed by this run";
    return { { "importer", "Ultimate No Mercy Importer" }, { "importer_version", "2.0.1" }, { "importer_build", __DATE__ },
        { "sources", std::move(sources) }, { "wrestlers", std::move(results) }, { "arenas", std::move(arena_results) },
        { "select_pages", page_result }, { "relationships", std::move(rivalry) }, { "cancelled", cancelled },
        { "test_status", test_status } };
}

ri::ojson review_import(const ri::fs::path& game, const Scan& scan, const std::vector<std::string>& wrestlers,
                        const std::vector<std::string>& arenas) {
    const auto root = installation(game);
    const std::set<std::string> want_w(wrestlers.begin(), wrestlers.end()), want_a(arenas.begin(), arenas.end());
    ojson out = { { "selected_wrestlers", ojson::array() }, { "selected_arenas", ojson::array() },
                  { "new", ojson::array() }, { "previously_imported", ojson::array() },
                  { "potential_conflicts", ojson::array() }, { "unsupported", ojson::array() },
                  { "partial_warnings", ojson::array() }, { "required_shared_assets", ojson::array() } };
    size_t to_write = 0;
    std::set<std::string> collections;
    for (const auto& w : scan.wrestlers) {
        if (!want_w.count(w.id)) continue;
        const std::string text = w.name + " (" + w.source + ")";
        out["selected_wrestlers"].push_back(text);
        if (w.installed) out["previously_imported"].push_back(text);
        else if (!w.importable) out["unsupported"].push_back(text + ": " + w.note);
        else {
            out["new"].push_back(text);
            ++to_write;
            collections.insert(w.source);
            if (w.compatibility == "partial") out["partial_warnings"].push_back(text + ": " + w.note);
        }
        for (const auto& variant : w.variants)
            out["potential_conflicts"].push_back(w.name + " ↔ " + variant + " (ayrı kimlik; üzerine yazılmaz)");
    }
    for (const auto& a : scan.arenas) {
        if (!want_a.count(a.id)) continue;
        const std::string text = a.name + " (" + a.source + ")";
        out["selected_arenas"].push_back(text);
        if (a.installed) out["previously_imported"].push_back(text);
        else if (!a.importable) out["unsupported"].push_back(text + ": " + a.note);
        else out["new"].push_back(text);
    }
    if (to_write) {
        out["required_shared_assets"].push_back("No Mercy USA Rev 1 ROM (hedef dosyalar, yalnızca okunur)");
        out["required_shared_assets"].push_back("firstrun/romimport yükleme haritaları (yalnızca okunur)");
    }
    // Disk estimate from the player's own earlier imports (folders with a conversion report), never a fixed guess.
    uintmax_t bytes = 0;
    size_t folders = 0, files = 0;
    const fs::path other = root / "wrestlers" / "Other";
    std::error_code error;
    if (fs::is_directory(other, error))
        for (const auto& collection : fs::directory_iterator(other, error)) {
            if (!collection.is_directory() || folders >= 40) continue;
            for (const auto& folder : fs::directory_iterator(collection.path(), error)) {
                if (folders >= 40) break;
                if (!fs::is_regular_file(folder.path() / "conversion.json", error)) continue;
                bytes += folder_bytes(folder.path(), files);
                ++folders;
            }
        }
    if (!to_write) out["estimated_disk_bytes"] = 0;
    else if (folders) out["estimated_disk_bytes"] = (bytes / folders) * to_write;
    else out["estimated_disk_bytes"] = nullptr;
    out["estimate_basis"] = folders ? strf("%zu mevcut aktarım klasörünün ortalaması", folders) : "karşılaştırılacak aktarım yok";
    out["writes"] = to_write;
    return out;
}

ri::fs::path save_import_report(const ri::fs::path& game, const ri::ojson& batch) {
    const auto root = installation(game);
    const fs::path folder = root / "import-reports";
    fs::create_directories(folder);
    const std::string name = "import-" + stamp();
    write_new_file(folder / (name + ".json"), batch.dump(2) + "\n");
    std::string text = "Ultimate No Mercy Importer - aktarım raporu\r\n\r\n";
    std::map<std::string, int> counts;
    const auto rows = [&](const char* key, const char* title) {
        if (!batch.contains(key) || batch[key].empty()) return;
        text += std::string(title) + "\r\n";
        for (const auto& row : batch[key]) {
            const auto status = row.value("status", std::string());
            ++counts[status];
            text += "  " + row.value("name", std::string()) + " [" + row.value("source", std::string()) + "] - " + status +
                    " - " + row.value("message", std::string()) + "\r\n";
        }
        text += "\r\n";
    };
    rows("wrestlers", "Güreşçiler");
    rows("arenas", "Arenalar");
    text += strf("Özet: %d tam, %d kısmi, %d mevcut, %d desteklenmeyen, %d başarısız\r\n", counts["success"], counts["partial"],
                 counts["existing"], counts["unsupported"], counts["failed"]);
    text += "Not: Derleme ve dönüştürücü denetimleri oyun içi testin yerini tutmaz.\r\n";
    write_new_file(folder / (name + ".txt"), text);
    return folder / (name + ".txt");
}

} // namespace importer

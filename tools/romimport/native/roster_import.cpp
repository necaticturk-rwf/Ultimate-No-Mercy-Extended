#define NOMINMAX
#include <windows.h>

#include "roster_import.h"
#include "importer_install.h"
#include "ecw_house_party_rom.h"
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

Adapters find_sources(Roms& roms, const fs::path& importer_data) {
    using Factory = std::unique_ptr<SourceAdapter> (*)(Roms&, const fs::path&);
    constexpr Factory registry[] = { saturday_night_source, monday_night_raw_source, ecw_house_party_source };
    Adapters active;
    for (const auto& make : registry)
        if (auto source = make(roms, importer_data)) active.push_back(std::move(source));
    return active;
}

using detail::installation;
using detail::InstallationLock;

struct DiskRoster {
    Taken ids;
    std::map<std::string, std::set<std::string>> groups;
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

Scan scan_game(const ri::fs::path& game) {
    Scan result;
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data);
    const auto disk = read_roster(root / "wrestlers");
    for (const auto& adapter : adapters) {
        result.sources.push_back(adapter->title());
        for (auto& wrestler : adapter->wrestlers()) {
            wrestler.installed = disk.ids.holds(wrestler.id);
            result.wrestlers.push_back(std::move(wrestler));
        }
    }
    if (result.wrestlers.empty()) {
        if (roms.has_unsupported_version(ECW_HOUSE_PARTY_GAME))
            result.message = "ECW House Party SK ROM bulundu. Aktarım için doğrulanmış USA v1.2 parmak izi gerekiyor.";
        else if (roms.has_unsupported_version(MONDAY_NIGHT_RAW_GAME))
            result.message = "Monday Night Raw ROM bulundu, ancak parmak izi desteklenen tam 1.1 sürümüyle eşleşmiyor.";
        else if (roms.has_unsupported_version(SATURDAY_NIGHT_GAME))
            result.message = "Saturday Night ROM bulundu, ancak parmak izi desteklenen tam USA v1.0 sürümüyle eşleşmiyor.";
        else
            result.message = "Oyun klasörünün roms dizininde desteklenen kaynak ROM bulunamadı.";
    } else if (!roms.rom("nomercy")) {
        result.message = "Add an authorized copy of WWF No Mercy USA Rev 1 to this game's roms directory.";
    } else if (!fs::is_regular_file(data / "loadmaps" / "van_sel.json")) {
        result.message = "This installation is missing the stock 0.87.0 Select load map.";
    } else {
        result.ready = true;
        result.message = "Select the wrestlers to import.";
    }
    return result;
}

ri::ojson import_game(const ri::fs::path& game, const std::vector<std::string>& selected, const Progress& progress,
                     bool update_pages, const ImportProfiles& profiles) {
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    InstallationLock lock(root);
    detail::check_game_closed(root);
    detail::check_no_pending_polish(root);
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data);
    if (adapters.empty()) fail("Tam ECW House Party SK v1.2, Monday Night Raw 1.1 veya Saturday Night USA v1.0 ROM'u gerekli.");
    if (!roms.rom("nomercy") || !fs::is_regular_file(data / "loadmaps" / "van_sel.json"))
        fail("The stock 0.87.0 load map and No Mercy USA Rev 1 ROM are required.");
    const fs::path root_wrestlers = root / "wrestlers";
    auto disk = read_roster(root_wrestlers);
    struct Job { SourceAdapter* adapter; Wrestler wrestler; };
    std::vector<Job> jobs;
    std::set<std::string> wanted(selected.begin(), selected.end());
    for (const auto& adapter : adapters)
        for (const auto& wrestler : adapter->wrestlers())
            if (selected.empty() || wanted.erase(wrestler.id)) jobs.push_back({ adapter.get(), wrestler });
    if (!wanted.empty()) fail("The selection contains an unknown wrestler ID.");
    const bool expanded_roster_job = std::any_of(jobs.begin(), jobs.end(), [&](const Job& job) {
        return job.wrestler.source != SATURDAY_NIGHT_TITLE && !disk.ids.holds(job.wrestler.id);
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
        try {
            if (disk.ids.holds(wrestler.id)) {
                result["status"] = "existing";
                result["message"] = "Existing wrestler kept.";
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
        if (progress && !progress(done, jobs.size(), result)) { cancelled = done < jobs.size(); break; }
    }
    const auto rescan = read_roster(root_wrestlers);
    for (auto& row : results) {
        if (row["status"] == "failed") continue;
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
    return { { "wrestlers", std::move(results) }, { "select_pages", page_result },
        { "relationships", std::move(rivalry) }, { "cancelled", cancelled } };
}

} // namespace importer

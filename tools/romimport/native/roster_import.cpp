#define NOMINMAX
#include <windows.h>

#include "roster_import.h"
#include "ri_place.h"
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
    constexpr Factory registry[] = { saturday_night_source };
    Adapters active;
    for (const auto& make : registry)
        if (auto source = make(roms, importer_data)) active.push_back(std::move(source));
    return active;
}

fs::path installation(const fs::path& game) {
    const auto root = fs::absolute(game).lexically_normal();
    if (!fs::is_regular_file(root / "Ultimate No Mercy.exe"))
        fail("Choose the folder containing Ultimate No Mercy.exe.");
    return root;
}

class InstallationLock {
public:
    explicit InstallationLock(const fs::path& game) {
        const fs::path lock = game / ".unm-roster-import.lock";
        handle_ = CreateFileW(lock.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
            FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE)
            fail("The importer could not lock this installation (Windows error %lu).", GetLastError());
    }
    ~InstallationLock() { CloseHandle(handle_); }
    InstallationLock(const InstallationLock&) = delete;
    InstallationLock& operator=(const InstallationLock&) = delete;
private:
    HANDLE handle_ = INVALID_HANDLE_VALUE;
};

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

ojson add_select_pages(const fs::path& game, const std::set<std::pair<std::string, std::string>>& groups) {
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
        if (pages.size() + additions.size() >= 32) fail("The active select page list has reached the stock limit.");
        // The stock game splits a source-game selector into nine-entry pages and handles
        // manually placed individual IDs first when they precede this page.
        additions.push_back({ { "name", name }, { "wrestlers", ojson::array({ { {"game", title} } }) } });
    }
    if (additions.empty()) return { { "status", "existing" } };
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
    ojson result = { { "status", "updated" } };
    if (existed) result["backup"] = utf8(backup.filename());
    return result;
}

bool partial(const ojson& report) {
    const auto& moves = report.at("moveset");
    const auto& media = report.at("assets");
    return !moves.at("unconverted").empty() || !moves.at("target_roundtrip_adjustments").empty() ||
        !moves.at("unmapped_nonzero_source_abilities").empty() ||
        media.at("music_status") == "failed" || media.at("video_status") == "source_clip_pending";
}
} // namespace

Scan scan_game(const ri::fs::path& game) {
    Scan result;
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data);
    Taken taken;
    taken.scan(root / "wrestlers");
    for (const auto& adapter : adapters) {
        result.sources.push_back(adapter->title());
        for (auto& wrestler : adapter->wrestlers()) {
            wrestler.installed = taken.holds(wrestler.id);
            result.wrestlers.push_back(std::move(wrestler));
        }
    }
    if (result.wrestlers.empty()) {
        result.message = roms.has_unsupported_version(ri::SATURDAY_NIGHT_GAME) ?
            "Saturday Night ROM found with an unsupported fingerprint. This adapter supports exact USA v1.0." :
            "No supported source ROM was found in this game's roms directory.";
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
                     bool update_pages) {
    const auto root = installation(game);
    const auto data = root / "firstrun" / "romimport";
    InstallationLock lock(root);
    Roms roms(root / "roms");
    auto adapters = find_sources(roms, data);
    if (adapters.empty()) fail("No supported source ROM was found. Add the exact Saturday Night USA v1.0 ROM.");
    if (!roms.rom("nomercy") || !fs::is_regular_file(data / "loadmaps" / "van_sel.json"))
        fail("The stock 0.87.0 load map and No Mercy USA Rev 1 ROM are required.");
    const fs::path root_wrestlers = root / "wrestlers";
    Taken taken;
    taken.scan(root_wrestlers);
    struct Job { SourceAdapter* adapter; Wrestler wrestler; };
    std::vector<Job> jobs;
    std::set<std::string> wanted(selected.begin(), selected.end());
    for (const auto& adapter : adapters)
        for (const auto& wrestler : adapter->wrestlers())
            if (selected.empty() || wanted.erase(wrestler.id)) jobs.push_back({ adapter.get(), wrestler });
    if (!wanted.empty()) fail("The selection contains an unknown wrestler ID.");

    ojson results = ojson::array();
    std::set<std::pair<std::string, std::string>> pages;
    size_t done = 0;
    bool cancelled = false;
    for (const auto& [adapter, wrestler] : jobs) {
        ojson result = { { "id", wrestler.id }, { "name", wrestler.name }, { "role", wrestler.role } };
        try {
            if (taken.holds(wrestler.id)) {
                result["status"] = "existing";
                result["message"] = "Existing wrestler kept.";
            } else {
                // Store each adapter in its own collection. The source ID, not the directory name,
                // supplies the permanent identity used by the game and by subsequent imports.
                const fs::path collection = root_wrestlers / "Other" / adapter->page_name();
                const fs::path output = collection / wrestler.id;
                if (fs::exists(output)) fail("That folder is already occupied by another wrestler.");
                fs::create_directories(collection);
                StagedFolder stage(collection);
                const auto report = adapter->write(wrestler.id, stage.path());
                stage.publish(output);
                taken.reserve(wrestler.id);
                result["status"] = partial(report) ? "partial" : "success";
                result["message"] = "Wrestler folder created.";
                result["report"] = utf8((output / "conversion.json").lexically_relative(root));
                result["details"] = report;
            }
            pages.emplace(adapter->title(), adapter->page_name());
        } catch (const std::exception& e) {
            result["status"] = "failed";
            result["message"] = e.what();
        }
        results.push_back(result);
        ++done;
        if (progress && !progress(done, jobs.size(), result)) { cancelled = done < jobs.size(); break; }
    }
    ojson page_result = { { "status", "skipped" } };
    if (update_pages && !pages.empty()) {
        try { page_result = add_select_pages(root, pages); }
        catch (const std::exception& e) { page_result = { { "status", "failed" }, { "message", e.what() } }; }
    }
    return { { "wrestlers", std::move(results) }, { "select_pages", page_result }, { "cancelled", cancelled } };
}

} // namespace importer

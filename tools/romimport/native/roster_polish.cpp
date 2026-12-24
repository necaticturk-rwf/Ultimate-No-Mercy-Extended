#define NOMINMAX
#include "importer_install.h"
#include "ecw_house_party_rom.h"
#include "monday_night_raw_rom.h"
#include "hulkamania_rom.h"
#include "diagnostics.h"
#include <cstdlib>
#include <tlhelp32.h>

#include "ri_saturdaynight.h"
#include "ri_mips.h"
#include "ri_place.h"
#include "roster_import.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <map>
#include <set>

namespace importer {
namespace {
using namespace ri;
using Snapshot = std::optional<Bytes>;
constexpr size_t FILE_LIMIT = 16u << 20;
const fs::path legacy_backups = ".unm-saturday-night-backups";
const fs::path backups = ".unm-roster-polish-backups";
const fs::path rival_path = "wrestlers/Saturday Night Rivalries/rivals.json";

std::string utf8(const fs::path& path) {
    const auto s = path.generic_u8string();
    return {s.begin(), s.end()};
}

class Handle {
public:
    explicit Handle(HANDLE h) : h(h) {}
    ~Handle() { if (h != INVALID_HANDLE_VALUE && h != nullptr) CloseHandle(h); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    HANDLE h;
};

void ensure_game_closed(const fs::path& root) {
    const Handle processes(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    PROCESSENTRY32W process{sizeof(PROCESSENTRY32W)};
    if (processes.h == INVALID_HANDLE_VALUE || !Process32FirstW(processes.h, &process))
        fail("Oyun işlemleri kontrol edilemedi.");
    do {
        if (_wcsicmp(process.szExeFile, L"Ultimate No Mercy.exe") != 0) continue;
        const Handle candidate(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process.th32ProcessID));
        std::wstring image(32768, L'\0');
        DWORD length = DWORD(image.size());
        std::error_code error;
        if (!candidate.h || !QueryFullProcessImageNameW(candidate.h, 0, image.data(), &length) ||
            fs::equivalent(fs::path(image.substr(0, length)), root / "Ultimate No Mercy.exe", error) || error)
            fail("Değişiklikleri uygulamadan önce Ultimate No Mercy'yi kapatın.");
    } while (Process32NextW(processes.h, &process));
    if (GetLastError() != ERROR_NO_MORE_FILES) fail("Oyun işlemleri kontrol edilemedi.");
}

Snapshot read_snapshot(const fs::path& root, const fs::path& relative) {
    if (relative.empty() || relative.has_root_path()) fail("Geçersiz güncelleme yolu.");
    for (const auto& part : relative) {
        if (part == "." || part == ".." || part.native().find(L':') != std::wstring::npos)
            fail("Geçersiz güncelleme yolu.");
    }
    auto path = root;
    for (const auto& part : relative) {
        path /= part;
        const DWORD flags = GetFileAttributesW(path.c_str());
        if (flags == INVALID_FILE_ATTRIBUTES) {
            const DWORD error = GetLastError();
            if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return {};
            fail("Dosya yolu okunamadı: %s (%lu)", utf8(relative).c_str(), error);
        }
        if (flags & FILE_ATTRIBUTE_REPARSE_POINT) fail("Bağlantılı klasör veya dosya korunuyor: %s", utf8(relative).c_str());
    }
    Bytes bytes;
    if (!fs::is_regular_file(path) || !read_file_if(path, bytes, FILE_LIMIT))
        fail("Dosya okunamadı veya boyut sınırını aştı: %s", utf8(relative).c_str());
    return bytes;
}

ojson json_of(const Snapshot& bytes, const fs::path& path) {
    if (!bytes) return nullptr;
    auto value = ojson::parse(std::string(bytes->begin(), bytes->end()), nullptr, false);
    if (!value.is_object()) fail("JSON nesnesi okunamadı: %s", utf8(path).c_str());
    return value;
}

Bytes json_bytes(const ojson& value) {
    const auto text = value.dump(2) + "\n";
    return Bytes(text.begin(), text.end());
}

void durable_new(const fs::path& path, const Bytes& bytes) {
    const Handle file(CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (file.h == INVALID_HANDLE_VALUE) fail("Yedek dosyası oluşturulamadı: %s (%lu)", utf8(path).c_str(), GetLastError());
    DWORD wrote = 0;
    if (!WriteFile(file.h, bytes.data(), DWORD(bytes.size()), &wrote, nullptr) || wrote != bytes.size() ||
        !FlushFileBuffers(file.h)) fail("Yedek dosyası kaydedilemedi: %s", utf8(path).c_str());
}

using Inventory = std::map<fs::path, bool>;
Inventory inventory(const fs::path& root) {
    Inventory found;
    const auto wrestlers = root / "wrestlers";
    if (!fs::is_directory(wrestlers)) return found;
    const DWORD attrs = GetFileAttributesW(wrestlers.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_REPARSE_POINT))
        fail("Güreşçi kök klasörü güvenli biçimde taranamadı.");
    int top = -1;
    for (auto it = fs::recursive_directory_iterator(wrestlers), end = fs::recursive_directory_iterator(); it != end; ++it) {
        const auto& path = it->path();
        if (!it->is_directory()) continue;
        const auto leaf = path.filename().native();
        if (leaf.empty() || leaf[0] == L'_' || leaf[0] == L'.' ||
            (GetFileAttributesW(path.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) {
            it.disable_recursion_pending();
            continue;
        }
        if (top >= 0 && it.depth() <= top) top = -1;
        if (fs::exists(path / "wrestler.json")) {
            found.emplace(path.lexically_relative(root) / "wrestler.json", true);
            if (top < 0) top = it.depth();
        } else if (top < 0 && fs::exists(path / "rivals.json")) {
            found.emplace(path.lexically_relative(root) / "rivals.json", false);
        }
    }
    if (fs::exists(wrestlers / "rivals.json")) found.emplace("wrestlers/rivals.json", false);
    return found;
}

std::vector<fs::path> journals(const fs::path& root, const fs::path& location) {
    const auto dir = root / location;
    const DWORD flags = GetFileAttributesW(dir.c_str());
    if (flags == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND) return {};
    if (flags == INVALID_FILE_ATTRIBUTES || !(flags & FILE_ATTRIBUTE_DIRECTORY))
        fail("Yedek dizini okunamadı.");
    if (flags & FILE_ATTRIBUTE_REPARSE_POINT)
        fail("Yedek dizini başka bir konuma yönlendiriliyor.");
    std::vector<fs::path> result;
    for (const auto& entry : fs::directory_iterator(dir)) {
        const auto folder = entry.path().lexically_relative(root);
        if (!entry.is_directory() || (GetFileAttributesW(entry.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (read_snapshot(root, folder / "journal.json") && !read_snapshot(root, folder / "rolled-back"))
            result.push_back(folder);
    }
    return result;
}

std::optional<fs::path> pending(const fs::path& root) {
    std::optional<fs::path> result;
    for (const auto& location : {backups, legacy_backups}) {
        for (const auto& folder : journals(root, location)) {
            if (read_snapshot(root, folder / "complete") && !read_snapshot(root, folder / "rollback-requested")) continue;
            if (result) fail("Birden fazla yarım kalmış güncelleme bulundu.");
            result = folder;
        }
    }
    return result;
}

ojson value_at(const ojson& value, const std::string& name) {
    const auto it = value.find(name);
    return it == value.end() ? ojson(nullptr) : *it;
}

bool same_json(const ojson& a, const ojson& b) {
    return nlohmann::json(a) == nlohmann::json(b);
}

bool owned(const ojson& current, const ojson& base, const ojson& target) {
    return same_json(current, base) || same_json(current, target);
}

ojson slot_json(const MoveSlot& slot) {
    return ojson::array({slot.m, slot.f2, slot.f3, slot.f4});
}

using Pair = std::pair<std::string, std::string>;
Pair pair_of(std::string a, std::string b) {
    if (b < a) std::swap(a, b);
    return {std::move(a), std::move(b)};
}

ojson generated_pair(const Pair& pair, const char* game) {
    return {{"pair", {pair.first, pair.second}}, {"source", game}};
}

struct Change {
    fs::path path;
    Bytes bytes;
    bool remove = false;     // (2026-12-22, Hulkamania repair) delete the file: a model part the conversion no longer has
};
} // namespace

struct PolishFiles {
    fs::path root;
    Inventory items;
    std::optional<fs::path> recovery;
    std::optional<fs::path> restore;
    ojson profiles = ojson::object();
    std::map<fs::path, Snapshot> seen;
    std::vector<Change> changes;
    std::string kind = "polish";   // the backup journal's kind ("hulkamania_repair" for the Hulkamania repair)

    const Snapshot& observe(const fs::path& p) {
        const auto it = seen.find(p);
        if (it != seen.end()) return it->second;
        return seen.emplace(p, read_snapshot(root, p)).first->second;
    }
    ojson json(const fs::path& p) { return json_of(observe(p), p); }
    void stage(const fs::path& p, Bytes bytes) {
        const auto& old = observe(p);
        if (old && bytes == *old) return;
        if (std::any_of(changes.begin(), changes.end(), [&](const Change& c) { return c.path == p; }))
            fail("Dosya aynı işlemde iki kez değiştirilemez: %s", utf8(p).c_str());
        changes.push_back({p, std::move(bytes)});
    }
    void stage_json(const fs::path& p, const ojson& value, const ojson& original) {
        if (!same_json(value, original)) stage(p, json_bytes(value));
    }
    void erase(const fs::path& p) {
        if (!observe(p)) return;
        if (std::any_of(changes.begin(), changes.end(), [&](const Change& c) { return c.path == p; }))
            fail("Dosya aynı işlemde iki kez değiştirilemez: %s", utf8(p).c_str());
        changes.push_back({p, {}, true});
    }
};

namespace {
void publish_file(const fs::path& root, const fs::path& relative, const fs::path& scratch,
                  const Snapshot& old, const Snapshot& next) {
    if (read_snapshot(root, relative) != old) fail("Dosya önizlemeden sonra değişti: %s", utf8(relative).c_str());
    if (!next) {
        if (!DeleteFileW((root / relative).c_str())) fail("Eklenen dosya geri alınamadı: %s", utf8(relative).c_str());
        return;
    }
    fs::create_directories((root / relative).parent_path());
    durable_new(scratch, *next);
    if (read_snapshot(root, relative) != old) fail("Dosya yazım sırasında değişti: %s", utf8(relative).c_str());
    if (!MoveFileExW(scratch.c_str(), (root / relative).c_str(), MOVEFILE_WRITE_THROUGH |
        (old ? MOVEFILE_REPLACE_EXISTING : 0))) fail("Dosya güncellenemedi: %s (%lu)", utf8(relative).c_str(), GetLastError());
}

fs::path tx_scratch(const fs::path& tx) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    return tx / strf("write-%lu-%lld.tmp", GetCurrentProcessId(), static_cast<long long>(ticks));
}

fs::path change_group(const fs::path& path) {
    // (a wrestler's model and moves folders belong to his folder: one unit when a later edit blocks a rollback)
    for (auto at = path.parent_path(); !at.empty() && at.has_filename(); at = at.parent_path())
        if (at.filename() == "moves" || at.filename() == "model") return at.parent_path();
    return path.parent_path();
}

bool guarded_kind(const ojson& kind) { return kind == "polish" || kind == "hulkamania_repair"; }

ojson journal_status(const Snapshot& bytes, const ojson& row) {
    const auto actual = bytes ? ojson(sha256_hex(*bytes)) : ojson(nullptr);
    return actual == row.at("after") ? "change" : (actual == row.at("before") ? "already" : "conflict");
}

fs::path journal_path(const ojson& row) {
    const auto path = fs::u8path(row.at("path").get<std::string>());
    if (path.empty() || *path.begin() != "wrestlers") fail("Yedek günlüğü desteklenmeyen bir yolu içeriyor.");
    return path;
}

ojson rollback(const fs::path& root, const fs::path& relative) {
    const auto tx = root / relative;
    const auto journal = json_of(read_snapshot(root, relative / "journal.json"), relative / "journal.json");
    if (journal.at("version") != 1 || !journal.at("files").is_array()) fail("Yedek günlüğü geçersiz.");
    ojson conflicts = ojson::array();
    const auto& entries = journal.at("files");
    std::set<fs::path> blocked;
    const auto kind = journal.find("kind");
    if (kind != journal.end() && guarded_kind(*kind)) {
        // A later edit to any file of a wrestler protects that wrestler's
        // packed, match and animation files as a unit.
        for (const auto& row : entries) {
            const auto path = journal_path(row);
            try {
                if (journal_status(read_snapshot(root, path), row) != "conflict") continue;
                fail("Dosya güncellemeden sonra düzenlenmiş.");
            } catch (const std::exception& e) {
                blocked.insert(change_group(path));
                conflicts.push_back({{"path", utf8(path)}, {"message", e.what()}});
            }
        }
    }
    for (size_t i = entries.size(); i-- > 0;) {
        const auto& row = entries[i];
        const auto path = journal_path(row);
        if (blocked.contains(change_group(path))) continue;
        const auto get = [&](const char* direction) -> Snapshot {
            if (row.at(direction).is_null()) return {};
            const auto bytes = read_snapshot(root, relative / (std::to_string(i) + "." + direction));
            if (!bytes || sha256_hex(*bytes) != row[direction].get<std::string>())
                fail("Yedek dosyasının sağlama toplamı eşleşmedi: %s", utf8(path).c_str());
            return bytes;
        };
        try {
            const auto before = get("before"), after = get("after"), current = read_snapshot(root, path);
            if (current == before) continue;
            if (current != after) fail("Dosya güncellemeden sonra düzenlenmiş.");
            publish_file(root, path, tx_scratch(tx), after, before);
        } catch (const std::exception& e) {
            if (kind != journal.end() && guarded_kind(*kind)) blocked.insert(change_group(path));
            conflicts.push_back({ {"path", utf8(path)}, {"message", e.what()} });
        }
    }
    if (conflicts.empty()) durable_new(tx / "rolled-back", Bytes{'1'});
    return { {"status", conflicts.empty() ? "rolled_back" : "recovery_conflict"},
        {"backup", utf8(relative)}, {"conflicts", conflicts} };
}

ojson write_transaction(const PolishFiles& plan, const char* kind) {
    if (plan.changes.empty()) return {{"status", "unchanged"}};
    if (inventory(plan.root) != plan.items) fail("Kadro dosyaları değişti. Önizlemeyi yeniden oluşturun.");
    for (const auto& [path, before] : plan.seen)
        if (before != read_snapshot(plan.root, path))
            fail("Önizlemeden sonra değişen dosya: %s", utf8(path).c_str());

    const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
    const auto relative = backups / strf("%lld-%lu", static_cast<long long>(stamp), GetCurrentProcessId());
    const auto tx = plan.root / relative;
    if (!fs::create_directories(tx)) fail("Yeni yedek klasörü oluşturulamadı.");
    ojson entries = ojson::array();
    for (size_t i = 0; i < plan.changes.size(); ++i) {
        const auto& change = plan.changes[i];
        const auto& before = plan.seen.at(change.path);
        if (before) durable_new(tx / (std::to_string(i) + ".before"), *before);
        if (!change.remove) durable_new(tx / (std::to_string(i) + ".after"), change.bytes);
        entries.push_back({{"path", utf8(change.path)}, {"before", before ? ojson(sha256_hex(*before)) : ojson(nullptr)},
            {"after", change.remove ? ojson(nullptr) : ojson(sha256_hex(change.bytes))}});
    }
    durable_new(tx / "journal.tmp", json_bytes({{"version", 1}, {"kind", kind}, {"files", entries}}));
    if (!MoveFileExW((tx / "journal.tmp").c_str(), (tx / "journal.json").c_str(), MOVEFILE_WRITE_THROUGH))
        fail("Yedek günlüğü etkinleştirilemedi.");
    try {
        const auto next = [](const Change& change) { return change.remove ? Snapshot() : Snapshot(change.bytes); };
        // (2.0.1) Test hooks for the Windows CI, never set in normal use: fail (and roll back) or end the process after N
        // published files, to prove a failed or interrupted update is rolled back and never taken for a success.
        const auto test_count = [](const char* name) { const char* v = std::getenv(name); return v && *v ? std::atol(v) : -1L; };
        const long fail_after = test_count("UNM_IMPORTER_TEST_FAIL_AFTER_FILES"), exit_after = test_count("UNM_IMPORTER_TEST_EXIT_AFTER_FILES");
        long published = 0;
        diag::linef("apply: backup %s, %zu files, journal written", utf8(relative).c_str(), plan.changes.size());
        for (const auto& change : plan.changes) {
            publish_file(plan.root, change.path, tx_scratch(tx), plan.seen.at(change.path), next(change));
            ++published;
            diag::line(std::string(change.remove ? "  deleted " : "  wrote ") + utf8(change.path));
            if (published == fail_after) fail("Test: güncelleme %ld dosyadan sonra bilerek durduruldu.", published);
            if (published == exit_after) { diag::line("TEST: process ends now (interrupted update)"); std::_Exit(7); }
        }
        for (const auto& change : plan.changes)
            if (read_snapshot(plan.root, change.path) != next(change))
                fail("Güncelleme yeniden okunamadı: %s", utf8(change.path).c_str());
        durable_new(tx / "complete.tmp", Bytes{'1'});
        if (!MoveFileExW((tx / "complete.tmp").c_str(), (tx / "complete").c_str(), MOVEFILE_WRITE_THROUGH))
            fail("Güncelleme tamamlandı işareti kaydedilemedi.");
    } catch (const std::exception& e) {
        diag::line(std::string("apply: FAILED, rolling back: ") + e.what());
        auto result = rollback(plan.root, relative);
        result["error"] = e.what();
        diag::line("apply: rollback status " + result.value("status", std::string()));
        return result;
    }
    diag::line("apply: every file read back and verified; update marked complete");
    return {{"status", "applied"}, {"backup", utf8(relative)}, {"files", entries.size()}};
}

struct RosterFiles {
    std::map<std::string, std::vector<fs::path>> by_id;
    std::vector<fs::path> rival_files;
};

// Same punctuation folding as the stock file loader. Check collisions before
// the engine could pick an unrelated folder and append a numeric suffix.
std::string roster_id(std::string_view text) {
    std::string id;
    for (const unsigned char c : text) {
        if (c >= 128 || std::isalnum(c) || c == '~') id += char(std::tolower(c));
        else if (!id.empty() && id.back() != '_') id += '_';
    }
    if (!id.empty() && id.back() == '_') id.pop_back();
    return id.empty() ? "wrestler" : id;
}

bool numeric_id(std::string_view id) {
    const auto hex = id.starts_with("0x") || id.starts_with("0X");
    if (hex) id.remove_prefix(2);
    return !id.empty() && std::all_of(id.begin(), id.end(), [hex](unsigned char c) {
        return hex ? std::isxdigit(c) != 0 : std::isdigit(c) != 0;
    });
}

RosterFiles discover(PolishFiles& plan) {
    RosterFiles roster;
    for (const auto& [file, wrestler] : plan.items) {
        if (!wrestler) { roster.rival_files.push_back(file); continue; }
        try {
            const auto record = plan.json(file);
            const auto field = value_at(record, "id");
            const auto name = field.is_string() && !numeric_id(field.get_ref<const std::string&>()) ?
                field.get<std::string>() : utf8(file.parent_path().filename());
            roster.by_id[roster_id(name)].push_back(file.parent_path());
        } catch (const Error&) {
            // Invalid files are ignored by the stock roster too.
        }
    }
    return roster;
}

ojson origin_edit(std::string field, const ojson& from, const ojson& to, const char* status) {
    return {{"field", std::move(field)}, {"old", from}, {"new", to}, {"status", status}};
}

bool three_way(const ojson& from, const ojson& to, const ojson& current, std::string field, ojson& changes,
               bool safe = true) {
    if (same_json(from, to)) return true;
    const bool allowed = safe && owned(current, from, to);
    changes.push_back(origin_edit(std::move(field), current, to,
        !allowed ? "conflict" : (same_json(current, to) ? "already" : "change")));
    return allowed;
}

class MoveFiles {
public:
    MoveFiles(PolishFiles& plan, fs::path folder, const SaturdayNightMoves& before, const SaturdayNightMoves& after)
        : plan_(plan), folder_(std::move(folder)), before_(before), after_(after),
          moves_file_(folder_ / "moves.json"), own_file_(folder_ / "moves/movex.json"),
          original_(plan_.json(moves_file_)), current_(original_), original_own_(plan_.json(own_file_)), own_(original_own_) {
        if (!current_.contains("slots") || !current_["slots"].is_array() || current_["slots"].size() != 292 ||
            (current_.contains("records") && !current_["records"].is_object()) ||
            !own_.contains("moves") || !own_["moves"].is_object())
            fail("Hareket dosyalarının biçimi değişmiş.");
    }

    bool matches(int slot, const SaturdayNightMoves& expected) {
        const auto& wanted = expected.slots.at("slots")[slot];
        return same_json(current_.at("slots")[slot], wanted) &&
            same_json(record(current_, slot), record(expected.slots, slot)) && dependencies(wanted, expected, false);
    }

    bool safe_to_replace(int slot) {
        if (!matches(slot, before_) && !matches(slot, after_)) return false;
        return dependencies(after_.slots.at("slots")[slot], after_, true);
    }

    bool differs(int slot) const {
        return !same_json(before_.slots.at("slots")[slot], after_.slots.at("slots")[slot]) ||
            !same_json(record(before_.slots, slot), record(after_.slots, slot));
    }

    void replace(int slot) {
        auto& current = current_["slots"][slot];
        const auto& next = after_.slots.at("slots")[slot];
        current = next;
        const auto key = std::to_string(slot);
        const auto rec = record(after_.slots, slot);
        if (rec.is_null()) {
            if (current_.contains("records")) current_["records"].erase(key);
        } else {
            current_["records"][key] = rec;
        }
        const auto name = own_key(next);
        if (name.empty()) return;
        const auto& move = after_.own_moves.at(name);
        for (const auto& file : animation_files(move)) {
            const auto path = folder_ / "moves" / file;
            if (!plan_.observe(path)) {
                const auto& bytes = after_.animations.at(file);
                if (new_animations_.insert(path).second) plan_.stage(path, bytes);
            }
        }
        if (!own_["moves"].contains(name)) own_["moves"][name] = move;
    }

    void stage() {
        plan_.stage_json(own_file_, own_, original_own_);
        plan_.stage_json(moves_file_, current_, original_);
    }

    const ojson& slot(int number) const { return current_.at("slots")[number]; }

private:
    static ojson record(const ojson& moves, int slot) {
        return value_at(value_at(moves, "records"), std::to_string(slot));
    }
    static std::string own_key(const ojson& slot) {
        if (!slot.is_array() || slot.empty() || !slot[0].is_string()) return {};
        const auto id = slot[0].get<std::string>();
        return id.starts_with("own:") ? id.substr(4) : std::string{};
    }
    static std::vector<std::string> animation_files(const ojson& move) {
        auto names = move.at("anims").get<std::vector<std::string>>();
        if (move.contains("then"))
            for (const auto& file : move["then"]["anims"]) names.push_back(file.get<std::string>());
        return names;
    }
    bool dependencies(const ojson& slot, const SaturdayNightMoves& expected, bool allow_new) {
        const auto name = own_key(slot);
        if (name.empty()) return true;
        const auto& wanted = expected.own_moves.at(name);
        const auto& moves = own_["moves"];
        if (moves.contains(name) ? !same_json(moves[name], wanted) : !allow_new) return false;
        for (const auto& file : animation_files(wanted)) {
            const auto& bytes = plan_.observe(folder_ / "moves" / file);
            if (bytes ? *bytes != expected.animations.at(file) : !allow_new) return false;
        }
        return true;
    }

    PolishFiles& plan_;
    fs::path folder_;
    const SaturdayNightMoves& before_;
    const SaturdayNightMoves& after_;
    fs::path moves_file_, own_file_;
    ojson original_, current_, original_own_, own_;
    std::set<fs::path> new_animations_;
};

ojson coverage(const SaturdayNightMoves& moves) {
    unsigned primary = 0, derived = 0, special = 0;
    for (const auto& row : moves.report.at("slots")) {
        if (row["category"] == "derived") { ++derived; continue; }
        ++primary;
        if (row["special"] == true) ++special;
    }
    return {{"primary", primary}, {"derived", derived}, {"special", special},
        {"missing_derived", moves.review.at("reported_missing_derived")},
        {"additional_missing_derived", moves.review.at("additional_missing_derived")},
        {"unconverted_reported", moves.report.at("unconverted").size()},
        {"unmapped_nonzero_abilities", moves.report.at("unmapped_nonzero_source_abilities").size()}};
}

void plan_wrestler(PolishFiles& plan, const fs::path& folder, WmHackMoveConverter& codec,
                   const SaturdayNightMoves& before, const SaturdayNightMoves& after, PolishProfile profile,
                   const std::string& id, const char* fingerprint, ojson& row) {
    const auto wrestler_path = folder / "wrestler.json";
    auto wrestler = plan.json(wrestler_path);
    const auto original = wrestler;
    const auto override = plan.json(folder / "wrestler.override.json");
    const auto report_path = folder / "conversion.json";
    ojson report;
    try { report = plan.json(report_path); }
    catch (const Error&) {
        row["report_conflict"] = "Mevcut conversion.json korundu.";
    }
    const auto prior = value_at(report, "combined_polish_v2");
    const bool report_origin = report.is_object() && value_at(report, "id") == id &&
        value_at(report, "source_sha256") == fingerprint && report.contains("moveset");
    const bool owns_prior_profile = report_origin && prior.is_object() && value_at(prior, "schema") == 1;
    const auto prior_review = value_at(prior, "source_review");
    const auto prior_enhanced = value_at(prior_review, "enhanced_cpu");

    const auto hex = wrestler.at("moveset").get<std::string>();
    const auto base = codec.unpack(before.packed_hex);
    const auto target = codec.unpack(after.packed_hex);
    const auto current = codec.unpack(hex);
    auto desired = current;
    const bool packed_owned = !override.contains("moveset") && !override.contains("source") &&
        !override.contains("replaces") && current.second[0] == base.second[0];
    ojson changes = ojson::array();
    row["baseline_coverage"] = coverage(before);
    row["proposed_coverage"] = coverage(after);
    MoveFiles moves(plan, folder, before, after);
    auto ability = [&](int field, const char* label, bool dependencies, int from) {
        if (from != target.second[field] && three_way(from, target.second[field], current.second[field], label, changes,
            packed_owned && dependencies))
            desired.second[field] = target.second[field];
    };

    for (const auto& signature : after.review.at("moves")) {
        const auto slots = signature.at("target_slots").get<std::vector<int>>();
        const int main = slots.front();
        if (base.first[main] == target.first[main] &&
            std::none_of(slots.begin(), slots.end(), [&](int slot) { return moves.differs(slot); })) continue;
        const bool safe = packed_owned && (current.first[main] == base.first[main] || current.first[main] == target.first[main]) &&
            std::all_of(slots.begin(), slots.end(), [&](int slot) { return moves.safe_to_replace(slot); });
        const bool already = current.first[main] == target.first[main] &&
            std::all_of(slots.begin(), slots.end(), [&](int slot) { return moves.matches(slot, after); });
        const char* status = !safe ? "conflict" : (already ? "already" : "change");
        auto match_before = ojson::array(), match_after = ojson::array();
        for (const int slot : slots) {
            match_before.push_back(moves.slot(slot));
            match_after.push_back(after.slots.at("slots")[slot]);
        }
        auto field = origin_edit(signature.at("change").get<std::string>(), match_before, match_after, status);
        field["slots"] = slots;
        field["packed_before"] = slot_json(current.first[main]);
        field["packed_after"] = slot_json(target.first[main]);
        field["evidence"] = signature;
        changes.push_back(std::move(field));
        if (safe && !already) {
            for (const int slot : slots) moves.replace(slot);
            desired.first[main] = target.first[main];
        }
    }
    const auto editor = value_at(after.review, "edit_mode_carriers");
    for (const auto& item : editor) {
        const int slot = item.at("slot");
        if (three_way(slot_json(base.first[slot]), slot_json(target.first[slot]), slot_json(current.first[slot]),
            "Edit Mode / " + std::to_string(slot), changes, packed_owned && moves.matches(slot, after)))
            desired.first[slot] = target.first[slot];
        changes.back()["evidence"] = item;
    }

    ability(1, "Stance / yetenek 1", true, base.second[1]);
    const auto preference = [&](int field, const char* label, int from, int dependency) {
        if (from == target.second[field]) return;
        ability(field, label, dependency > 0 && moves.matches(dependency, after) &&
            desired.first[dependency] == target.first[dependency], from);
    };
    preference(45, "CPU birinci tercih / yetenek 45", base.second[45], target.second[45]);
    int old_secondary = base.second[48], cpu_dependency = target.second[48];
    if (profile == PolishProfile::original && owns_prior_profile && value_at(prior, "profile") == profile_name(PolishProfile::enhanced) &&
        id == "monday_night_raw_1_1_0902" && value_at(prior_enhanced, "enhanced") == 196 &&
        value_at(prior_enhanced, "original") == 0 && !cpu_dependency) {
        old_secondary = cpu_dependency = 196;
    }
    const bool selecting_enhanced_cpu = profile == PolishProfile::enhanced && after.review.contains("enhanced_cpu");
    if (selecting_enhanced_cpu && (!report_origin || (!prior.is_null() && !owns_prior_profile))) {
        changes.push_back(origin_edit("CPU ikinci tercih / yetenek 48", current.second[48], target.second[48], "conflict"));
        row["report_conflict"] = "Profil geri dönüşü için mevcut kaynak raporu doğrulanamadı.";
    } else {
        preference(48, "CPU ikinci tercih / yetenek 48", old_secondary, cpu_dependency);
    }
    row["installed_before"] = {{"stance", current.second[1]}, {"cpu_primary", current.second[45]}, {"cpu_secondary", current.second[48]}};
    row["proposed_after"] = {{"stance", desired.second[1]}, {"cpu_primary", desired.second[45]}, {"cpu_secondary", desired.second[48]}};
    if (override.contains("moveset")) row["user_moveset_override"] = true;
    wrestler["moveset"] = codec.patch(hex, current, desired);
    moves.stage();
    plan.stage_json(wrestler_path, wrestler, original);

    ojson written_fields = ojson::array();
    for (const auto& field : changes) if (field.at("status") == "change") written_fields.push_back(field);
    row["fields"] = std::move(changes);
    if (written_fields.empty()) return;
    if (!report_origin || (!prior.is_null() && !owns_prior_profile)) {
        row["report_conflict"] = "Önceki conversion.json saklandı. Uygulanan alanlar işlem raporunda.";
        return;
    }
    // Keep the original source report and any unknown metadata, including the
    // pilot's legacy report. The receipt describes only fields written here.
    const auto original_report = report;
    auto receipt = prior.is_object() ? prior : ojson::object();
    receipt["schema"] = 1;
    receipt["profile"] = profile_name(profile);
    receipt["source_review"] = after.review;
    receipt["fields"] = written_fields;
    receipt["installed"] = row["proposed_after"];
    report["combined_polish_v2"] = std::move(receipt);
    plan.stage_json(report_path, report, original_report);
}

std::optional<std::string> stable_member(const ojson& member, const RosterFiles& roster, const fs::path& collection) {
    const auto id = member.is_object() ? value_at(member, "id") : member;
    if (!id.is_string()) return {};
    const auto& raw = id.get_ref<const std::string&>();
    if (numeric_id(raw)) return {};
    const auto name = roster_id(raw);
    if (collection != "wrestlers") {
        for (const auto& [key, folders] : roster.by_id) for (const auto& folder : folders) {
            const auto below = folder.lexically_relative(collection);
            if (!below.empty() && *below.begin() != ".." && roster_id(utf8(folder.filename())) == name) return key;
        }
    }
    return name;
}

ojson plan_rivals(PolishFiles& plan, const RosterFiles& roster, const std::map<std::string, ojson>& relations,
                 const fs::path& file_path = rival_path, const char* owner = "saturday_night_importer",
                 const char* game = SATURDAY_NIGHT_GAME) {
    std::set<Pair> candidates, suppressed;
    size_t eligible = 0, missing = 0, accompaniment = 0, unknown = 0;
    for (const auto& [id, list] : relations) for (const auto& rel : list) {
        if (rel.at("target_id").is_null()) { ++unknown; continue; }
        if (rel.at("source_field") == 34) { ++accompaniment; continue; }
        const auto target = rel.at("target_id").get<std::string>();
        if (!relations.contains(target) || id == target) { ++missing; continue; }
        ++eligible;
        candidates.insert(pair_of(id, target));
    }
    ojson result = {{"source_rival_references", eligible}, {"accompaniment_metadata_only", accompaniment},
        {"unknown_source_ids", unknown}, {"uninstalled_endpoints", missing}, {"pairs", ojson::array()}};
    if (candidates.empty()) return result;

    for (const auto& file : roster.rival_files) {
        if (file == file_path) continue;
        const auto rules = plan.json(file);
        if (!rules.contains("not_rivals")) continue;
        if (!rules["not_rivals"].is_array()) {
            result["conflict"] = "Mevcut açık rakip istisnaları okunamadı.";
            return result;
        }
        for (const auto& item : rules["not_rivals"]) {
            const auto& pair = item.is_object() && item.contains("pair") ? item["pair"] : item;
            if (!pair.is_array() || pair.size() != 2) continue;
            const auto a = stable_member(pair[0], roster, file.parent_path());
            const auto b = stable_member(pair[1], roster, file.parent_path());
            if (!a || !b) {
                result["conflict"] = "Mevcut rakip istisnasında değişken sayısal kimlik kullanılıyor.";
                return result;
            }
            suppressed.insert(pair_of(*a, *b));
        }
    }
    for (const auto& [id, folders] : roster.by_id) for (const auto& folder : folders) {
        const auto inside = folder.lexically_relative(file_path.parent_path());
        if (!inside.empty() && *inside.begin() != "..") {
            result["conflict"] = "Rakip dosyasının klasörü bir güreşçi için kullanılıyor.";
            return result;
        }
    }
    const auto original = plan.json(file_path);
    auto rules = original.is_null() ? ojson{{owner, 1}, {"rivals", ojson::array()}} : original;
    if (!rules.is_object() || rules.value(owner, 0) != 1 || !rules.contains("rivals") || !rules["rivals"].is_array()) {
        result["conflict"] = "Mevcut rakip dosyası kullanıcıya ait.";
        return result;
    }
    // The stock reader gives collection files precedence over the root file.
    // Remove only our former pairs if the player has since excluded them.
    for (const auto& pair : suppressed) {
        auto& rivals = rules["rivals"];
        for (auto it = rivals.begin(); it != rivals.end();)
            if (same_json(*it, generated_pair(pair, game))) it = rivals.erase(it);
            else ++it;
    }
    for (const auto& pair : candidates) {
        const auto generated = generated_pair(pair, game);
        const auto ids = generated["pair"];
        const auto& existing = rules["rivals"];
        if (suppressed.contains(pair)) {
            result["pairs"].push_back({{"pair", ids}, {"status", "conflict"}});
            continue;
        }
        const bool present = std::any_of(existing.begin(), existing.end(), [&](const ojson& item) {
            return item.is_object() ? same_json(value_at(item, "pair"), ids) : same_json(item, ids);
        });
        bool local_exclusion = false;
        const auto exclusions = value_at(rules, "not_rivals");
        if (!exclusions.is_null() && !exclusions.is_array()) {
            result["conflict"] = "Mevcut açık rakip istisnaları okunamadı.";
            return result;
        }
        for (const auto& row : exclusions) {
            const auto pair_value = row.is_object() ? value_at(row, "pair") : row;
            if (!pair_value.is_array() || pair_value.size() != 2) continue;
            const auto a = stable_member(pair_value[0], roster, file_path.parent_path());
            const auto b = stable_member(pair_value[1], roster, file_path.parent_path());
            local_exclusion = local_exclusion || !a || !b || pair_of(*a, *b) == pair;
        }
        if (!present && !local_exclusion) rules["rivals"].push_back(generated);
        result["pairs"].push_back({{"pair", ids}, {"status", local_exclusion ? "conflict" : (present ? "already" : "change")}});
    }
    if (!rules["rivals"].empty() || !original.is_null()) plan.stage_json(file_path, rules, original);
    return result;
}

bool verified_origin(const ojson& record, const WmRecord& source, const char* game = SATURDAY_NIGHT_GAME,
                     const char* title = SATURDAY_NIGHT_TITLE) {
    const auto origin = value_at(record, "source");
    return !record.contains("replaces") && origin.is_object() && origin.value("game", "") == title &&
        origin.value("rom_sha256", "") == game_info(game)->sha256 &&
        id_key(origin.value("code", "")) == id_key(strf("0x%04X", source.id));
}

std::string preview_hash(const PolishFiles& plan) {
    ojson items = ojson::array();
    items.push_back({utf8(plan.root), plan.profiles});
    if (plan.recovery || plan.restore) {
        const auto& path = plan.recovery ? *plan.recovery : *plan.restore;
        const auto journal = read_snapshot(plan.root, path / "journal.json");
        if (!journal) fail("Yedek günlüğü artık yerinde değil.");
        items.push_back({utf8(path), sha256_hex(*journal), bool(plan.restore)});
    }
    if (!plan.recovery) {
        for (const auto& [path, bytes] : plan.seen)
            items.push_back({utf8(path), bytes ? ojson(sha256_hex(*bytes)) : ojson(nullptr)});
        for (const auto& change : plan.changes)
            items.push_back({utf8(change.path), change.remove ? ojson("remove") : ojson(sha256_hex(change.bytes))});
    }
    return sha256_hex(json_bytes(items));
}
} // namespace

const char* profile_name(PolishProfile profile) {
    return profile == PolishProfile::enhanced ? "Enhanced Wrestler Authenticity" : "Original ROM Accurate";
}

namespace {
std::shared_ptr<PolishFiles> start_preview(const fs::path& game) {
    auto plan = std::make_shared<PolishFiles>();
    plan->root = fs::canonical(detail::installation(game));
    ensure_game_closed(plan->root);
    plan->recovery = pending(plan->root);
    return plan;
}

PolishPreview recovery_preview(const std::shared_ptr<PolishFiles>& plan) {
    return {{{"status", "recovery_required"}, {"backup", utf8(*plan->recovery)},
        {"preview_id", preview_hash(*plan)}}, plan};
}

ojson plan_collection(PolishFiles& plan, const RosterFiles& roster, Roms& roms, const WmHackRom& source,
                      PolishProfile profile, ojson& rows) {
    const bool saturday = std::string_view(source.game()) == SATURDAY_NIGHT_GAME;
    const auto* fingerprint = game_info(source.game())->sha256;
    WmHackMoveConverter codec(roms, plan.root / "firstrun/romimport", source);
    size_t reviewed = 0, installed = 0;
    for (const auto& record : source.roster()) {
        if (!record.moves || !record.abilities || !installable(source.role(record))) continue;
        ++reviewed;
        const auto id = source.id(record);
        const auto location = roster.by_id.find(roster_id(id));
        if (location == roster.by_id.end()) continue;
        ++installed;
        std::string name, short_name;
        wm_names(record.raw_name, name, short_name);
        ojson row = {{"id", id}, {"name", saturday_night_text(name)}, {"pack", source.game()},
            {"profile", profile_name(profile)}, {"fields", ojson::array()}};
        const auto checkpoint = plan.changes.size();
        try {
            if (location->second.size() != 1) fail("Kalıcı güreşçi kimliği birden fazla klasörde var.");
            const auto& folder = location->second.front();
            if (!verified_origin(plan.json(folder / "wrestler.json"), record, source.game(), source.title()))
                fail("Kaynak ROM ve güreşçi kimliği doğrulanamadı.");
            const auto before = codec.convert(record, saturday ? 0u : unsigned(SN_ALL_FIXES));
            const auto after = codec.convert(record, move_fixes(profile));
            row["path"] = utf8(folder);
            plan_wrestler(plan, folder, codec, before, after, profile, id, fingerprint, row);
        } catch (const std::exception& e) {
            plan.changes.resize(checkpoint);
            row["fields"] = ojson::array();
            row["conflict"] = e.what();
        }
        rows.push_back(std::move(row));
    }
    return {{"source", source.title()}, {"profile", profile_name(profile)}, {"source_roster", reviewed}, {"installed", installed}};
}

std::optional<fs::path> last_completed(const fs::path& root) {
    std::optional<fs::path> latest;
    for (const auto& folder : journals(root, backups)) {
        if (!read_snapshot(root, folder / "complete")) continue;
        const auto journal = json_of(read_snapshot(root, folder / "journal.json"), folder / "journal.json");
        if (guarded_kind(value_at(journal, "kind")) && (!latest || folder > *latest)) latest = folder;
    }
    return latest;
}
} // namespace

PolishPreview preview_roster_polish(const fs::path& game, const PolishOptions& options) {
    auto plan = start_preview(game);
    if (plan->recovery) return recovery_preview(plan);
    if (!options.saturday && !options.monday) fail("Rötuş için en az bir koleksiyon seçin.");
    plan->items = inventory(plan->root);
    const auto roster = discover(*plan);
    Roms roms(plan->root / "roms");
    ojson packs = ojson::array(), rows = ojson::array();
    const auto add = [&](const auto& make_source, const char* game_id, const char* title, PolishProfile profile) {
        plan->profiles[game_id] = profile_name(profile);
        const auto has_imported_id = std::any_of(roster.by_id.begin(), roster.by_id.end(), [&](const auto& entry) {
            return entry.first.starts_with(std::string(game_id) + "_");
        });
        if (!has_imported_id) {
            packs.push_back({{"source", title}, {"profile", profile_name(profile)}, {"installed", 0}});
            return;
        }
        const auto image = roms.rom(game_id);
        if (!image) fail("Kurulu kadronun kaynağını doğrulamak için şu yerel ROM gerekli: %s.", title);
        if (!roms.rom("nomercy")) fail("Yerel WWF No Mercy USA Rev 1 ROM'u gerekli.");
        packs.push_back(plan_collection(*plan, roster, roms, make_source(*image), profile, rows));
    };
    if (options.saturday)
        add([](const Bytes& rom) { return SaturdayNightRom(rom); }, SATURDAY_NIGHT_GAME, SATURDAY_NIGHT_TITLE, *options.saturday);
    if (options.monday)
        add([](const Bytes& rom) { return MondayNightRawRom(rom); }, MONDAY_NIGHT_RAW_GAME, MONDAY_NIGHT_RAW_TITLE, *options.monday);
    ojson files = ojson::array();
    for (const auto& change : plan->changes) files.push_back(utf8(change.path));
    return {{{"status", plan->changes.empty() ? "unchanged" : "preview"},
        {"preview_id", preview_hash(*plan)}, {"files", plan->changes.size()}, {"paths", std::move(files)},
        {"packs", std::move(packs)}, {"wrestlers", std::move(rows)},
        {"relationships", {{"status", "preserved"}, {"pairs", ojson::array()}}}}, plan};
}

PolishPreview preview_polish_rollback(const fs::path& game) {
    auto plan = start_preview(game);
    if (plan->recovery) return recovery_preview(plan);
    plan->restore = last_completed(plan->root);
    if (!plan->restore) return {{{"status", "unchanged"}, {"files", 0}}, plan};
    const auto path = *plan->restore / "journal.json";
    const auto journal = json_of(plan->observe(path), path);
    ojson files = ojson::array();
    std::set<fs::path> blocked;
    for (const auto& row : journal.at("files")) {
        const auto relative = journal_path(row);
        const auto status = journal_status(plan->observe(relative), row);
        if (status == "conflict") blocked.insert(change_group(relative));
        files.push_back({{"path", utf8(relative)}, {"status", status}});
    }
    for (auto& file : files)
        if (blocked.contains(change_group(journal_path(file)))) file["status"] = "conflict";
    return {{{"status", "rollback_preview"}, {"backup", utf8(*plan->restore)}, {"paths", std::move(files)},
        {"preview_id", preview_hash(*plan)}}, plan};
}

namespace {
// ---- Hulkamania 64 Beta 2: repair of wrestlers installed by earlier importer builds (2026-12-22) ----------------------
// What the earlier builds wrote is regenerated byte for byte (HulkamaniaBeta2Rom::set_legacy_image, WM_HACK_LEGACY_TAUNTS)
// next to what this build writes, and each installed file or field is compared with both: equal to this build's --
// "already"; equal to the earlier build's -- "change"; anything else is the player's -- "conflict", kept unless the player
// chose to overwrite it. The wrestler's model folder is one unit (its parts' names follow their contents).
using FileMap = std::map<fs::path, Bytes>;

FileMap files_under(const fs::path& base) {
    FileMap out;
    if (!fs::is_directory(base)) return out;
    for (const auto& entry : fs::recursive_directory_iterator(base)) {
        if (!entry.is_regular_file()) continue;
        Bytes bytes;
        if (!read_file_if(entry.path(), bytes, FILE_LIMIT)) fail("Onarım için üretilen dosya okunamadı.");
        out.emplace(entry.path().lexically_relative(base), std::move(bytes));
    }
    return out;
}

FileMap installed_under(PolishFiles& plan, const fs::path& folder, const fs::path& part) {
    FileMap out;
    const auto base = plan.root / folder / part;
    if (!fs::is_directory(base)) return out;
    for (auto it = fs::recursive_directory_iterator(base), end = fs::recursive_directory_iterator(); it != end; ++it) {
        const auto relative = it->path().lexically_relative(plan.root);
        if (it->is_directory()) continue;
        const auto& bytes = plan.observe(relative);   // (refuses links and oversized files)
        if (bytes) out.emplace(it->path().lexically_relative(base), *bytes);
    }
    return out;
}

const char* three_state(bool now_new, bool now_old) { return now_new ? "already" : (now_old ? "change" : "conflict"); }

class TempFolder {
public:
    TempFolder() : path_(fs::temp_directory_path() / strf("unm-hulkamania-repair-%lld-%lu",
        static_cast<long long>(std::chrono::steady_clock::now().time_since_epoch().count()), GetCurrentProcessId())) {
        fs::create_directories(path_);
    }
    ~TempFolder() { std::error_code ignored; fs::remove_all(path_, ignored); }
    const fs::path& path() const { return path_; }
private:
    fs::path path_;
};

// (2.0.1) Reads that never touch a missing key or index: const operator[] on one is undefined behaviour in nlohmann.
ojson slot_at(const ojson& moves, int slot) {
    const auto slots = value_at(moves, "slots");
    return slots.is_array() && size_t(slot) < slots.size() ? slots[size_t(slot)] : ojson(nullptr);
}
ojson record_at(const ojson& moves, const std::string& key) {
    const auto records = value_at(moves, "records");
    return records.is_object() ? value_at(records, key) : ojson(nullptr);
}

void repair_hulkamania_wrestler(PolishFiles& plan, const fs::path& folder, const fs::path& fresh, const fs::path& old,
                                bool overwrite, ojson& fields) {
    const auto decide = [&](const char* status) { return std::string_view(status) == "change" ||
        (overwrite && std::string_view(status) == "conflict"); };
    const auto row = [&](std::string field, const char* status, const char* note = nullptr) {
        ojson r = {{"field", std::move(field)}, {"status", status}};
        if (overwrite && std::string_view(status) == "conflict") r["status"] = "change", r["overwrite"] = true;
        if (note) r["note"] = note;
        fields.push_back(std::move(r));
    };
    // The model folder: textures, palettes, descriptors -- where the skin, hair and face fix lands.
    bool model_updated = false;
    {
        const auto now = installed_under(plan, folder, "model"), want = files_under(fresh / "model"),
                   was = files_under(old / "model");
        const char* status = three_state(now == want, now == was);
        if (decide(status)) {
            model_updated = true;
            for (const auto& [name, bytes] : want) plan.stage(folder / "model" / name, bytes);
            for (const auto& [name, bytes] : now) if (!want.contains(name)) plan.erase(folder / "model" / name);
        }
        row("model (ten, saç, yüz paletleri ve texture'lar)", status,
            std::string_view(status) == "conflict" ? "Model klasörü bu importer'ın yazdığından farklı (elle değiştirilmiş)." : nullptr);
    }
    // The portraits.
    for (const char* name : {"photo.bin", "photo_c1.bin", "photo_c2.bin", "photo_c3.bin"}) {
        Bytes want, was;
        const bool has_want = read_file_if(fresh / name, want, FILE_LIMIT), has_was = read_file_if(old / name, was, FILE_LIMIT);
        const auto& now = plan.observe(folder / name);
        if (!has_want) continue;
        const char* status = three_state(now && *now == want, has_was && now && *now == was);
        if (decide(status)) plan.stage(folder / name, want);
        row(name, status, std::string_view(status) == "conflict" ? "Portre değiştirilmiş veya silinmiş (özel portre korunur)." : nullptr);
    }
    // moves.json: the taunt slots (227 .. 235) and their record edits; every other slot and key stays as it is.
    {
        Bytes want_bytes, was_bytes;
        if (!read_file_if(fresh / "moves.json", want_bytes, FILE_LIMIT) || !read_file_if(old / "moves.json", was_bytes, FILE_LIMIT))
            fail("Onarım için hareket seti üretilemedi.");
        const auto path = folder / "moves.json";
        const auto& now = plan.observe(path);
        const auto want = json_of(Snapshot(want_bytes), path), was = json_of(Snapshot(was_bytes), path);
        if (!value_at(want, "slots").is_array() || value_at(want, "slots").size() < 236 ||
            !value_at(was, "slots").is_array() || value_at(was, "slots").size() < 236)
            fail("Onarım için üretilen hareket seti beklenen slotları içermiyor.");
        if (now && *now == want_bytes) {
            row("moves.json taunt slotları 227-235", "already");
        } else if (now && *now == was_bytes) {
            plan.stage(path, want_bytes);
            for (int slot = 227; slot <= 235; ++slot)
                if (!same_json(slot_at(was, slot), slot_at(want, slot)) ||
                    !same_json(record_at(was, std::to_string(slot)), record_at(want, std::to_string(slot))))
                    row(strf("moves.json slot %d", slot), "change");
        } else if (!now) {
            row("moves.json", "conflict", "Dosya silinmiş; yeniden oluşturulmaz.");
        } else {
            auto current = json_of(now, path), edited = current;
            const bool canonical = json_bytes(current) == *now;
            if (!current.contains("slots") || !current["slots"].is_array() || current["slots"].size() != 292)
                fail("moves.json beklenen 292 slotu içermiyor.");
            for (int slot = 227; slot <= 235; ++slot) {
                const auto key = std::to_string(slot);
                const ojson cur_slot = current["slots"][slot], cur_rec = current.contains("records") ? value_at(current["records"], key) : ojson(nullptr);
                const ojson want_slot = slot_at(want, slot), want_rec = record_at(want, key);
                const ojson was_slot = slot_at(was, slot), was_rec = record_at(was, key);
                if (same_json(was_slot, want_slot) && same_json(was_rec, want_rec)) continue;
                const char* status = three_state(same_json(cur_slot, want_slot) && same_json(cur_rec, want_rec),
                                                 same_json(cur_slot, was_slot) && same_json(cur_rec, was_rec));
                const char* note = nullptr;
                if (std::string_view(status) == "change" && !canonical && !overwrite) {
                    status = "conflict";
                    note = "moves.json elle biçimlendirilmiş veya yorum içeriyor; otomatik birleştirilmedi.";
                } else if (std::string_view(status) == "conflict") {
                    note = "Taunt slotu kullanıcı tarafından değiştirilmiş; korunur.";
                }
                if (decide(status)) {
                    edited["slots"][slot] = want_slot;
                    if (!edited.contains("records") || !edited["records"].is_object()) edited["records"] = ojson::object();
                    if (want_rec.is_null()) edited["records"].erase(key); else edited["records"][key] = want_rec;
                }
                row(strf("moves.json slot %d", slot), status, note);
            }
            plan.stage_json(path, edited, current);
        }
    }
    // wrestler.json: only its packed Edit Mode moveset (the same taunts); names, stats and every other field are the
    // player's. The packed string is replaced in place, so the file's own layout and comments stay.
    {
        Bytes want_bytes, was_bytes;
        if (!read_file_if(fresh / "wrestler.json", want_bytes, FILE_LIMIT) || !read_file_if(old / "wrestler.json", was_bytes, FILE_LIMIT))
            fail("Onarım için wrestler.json üretilemedi.");
        const auto path = folder / "wrestler.json";
        const auto& now = plan.observe(path);
        const auto want = json_of(Snapshot(want_bytes), path), was = json_of(Snapshot(was_bytes), path);
        const auto cur = json_of(now, path);
        const auto cur_set = value_at(cur, "moveset"), want_set = value_at(want, "moveset"), was_set = value_at(was, "moveset");
        if (!same_json(was_set, want_set)) {
            const char* status = three_state(same_json(cur_set, want_set), same_json(cur_set, was_set));
            const char* note = std::string_view(status) == "conflict" ? "Edit Mode hareket seti değiştirilmiş; korunur." : nullptr;
            if (decide(status) && cur_set.is_string() && want_set.is_string()) {
                std::string text(now->begin(), now->end());
                const std::string from = "\"" + cur_set.get<std::string>() + "\"", to = "\"" + want_set.get<std::string>() + "\"";
                const auto at = text.find(from);
                if (at == std::string::npos || text.find(from, at + 1) != std::string::npos) {
                    status = "conflict";
                    note = "Paketlenmiş hareket seti dosyada tek ve açık biçimde bulunamadı; korunur.";
                } else {
                    text.replace(at, from.size(), to);
                    plan.stage(path, Bytes(text.begin(), text.end()));
                    if (std::string_view(status) == "conflict") status = "change", note = "Kullanıcı seçimiyle üzerine yazıldı.";
                }
            } else if (decide(status)) {
                status = "conflict";
                note = "moveset alanı beklenen biçimde değil; korunur.";
            }
            fields.push_back({{"field", "wrestler.json moveset (Edit Mode)"}, {"status", status}});
            if (note) fields.back()["note"] = note;
        }
    }
    // conversion.json: the importer's own report of the conversion (diagnostics, never read by the game), renewed with the
    // model it describes while it is still an importer report for this wrestler.
    {
        Bytes want;
        const auto path = folder / "conversion.json";
        const auto& now = plan.observe(path);
        if (model_updated && now && read_file_if(fresh / "conversion.json", want, FILE_LIMIT) && *now != want) {
            const auto mine = json_of(Snapshot(want), path);
            const auto current = ojson::parse(std::string(now->begin(), now->end()), nullptr, false);
            if (current.is_object() && current.value("source", "") == mine.value("source", "") &&
                current.value("id", "") == mine.value("id", "")) plan.stage(path, want);
        }
    }
}
} // namespace

namespace {
// (2.0.1) What would keep a repaired value from showing in the game: the player's own override of the same fields.
// Reported, never changed.
ojson override_masks(PolishFiles& plan, const fs::path& folder) {
    ojson masked = ojson::array();
    // a full-detail model (hd.bin) is drawn instead of model\ when the player has one
    if (fs::exists(plan.root / folder / "hd.bin")) masked.push_back("hd.bin");
    const auto& bytes = plan.observe(folder / "wrestler.override.json");
    if (!bytes) return masked;
    const auto value = ojson::parse(std::string(bytes->begin(), bytes->end()), nullptr, false, true);
    if (!value.is_object()) return masked;
    for (const char* key : {"model", "looks", "moveset", "photo", "photos", "costumes"})
        if (value.contains(key)) masked.push_back(key);
    return masked;
}

struct RepairCandidate {
    std::string id, name;
    const WmRecord* record = nullptr;   // (fixture mode: none)
    std::vector<fs::path> folders;
};

void copy_tree(const fs::path& from, const fs::path& to) {
    if (!fs::is_directory(from)) fail("Test verisi eksik: %s", utf8(from).c_str());
    fs::create_directories(to);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
}
} // namespace

PolishPreview preview_hulkamania_repair(const fs::path& game, const std::vector<std::string>& ids, bool overwrite,
                                        const fs::path& rom_file, const RepairHooks& hooks) {
    const auto say = [](const std::string& text) { diag::line(text); };
    say(strf("repair preview: start (selected %zu, overwrite %s, rom file %s)", ids.size(), overwrite ? "yes" : "no",
             rom_file.empty() ? "roms folder" : "given"));
    auto plan = start_preview(game);
    if (plan->recovery) {
        say("repair preview: an unfinished update journal blocks new work: " + utf8(*plan->recovery));
        return recovery_preview(plan);
    }
    plan->kind = "hulkamania_repair";
    plan->profiles[HULKAMANIA_BETA2_GAME] = overwrite ? "repair-overwrite" : "repair";
    plan->items = inventory(plan->root);
    const auto roster = discover(*plan);
    say(strf("repair preview: %zu wrestler folders in the installation", plan->items.size()));
    const bool fixture = !hooks.fixture.empty();
    Roms roms(plan->root / "roms");
    std::shared_ptr<const Bytes> image;
    std::unique_ptr<HulkamaniaBeta2Rom> rom;
    std::vector<RepairCandidate> candidates;
    size_t reviewed = 0;
    if (fixture) {
        // Test only (ri_cli --fixture, the Windows CI): the regenerated outputs come from <fixture>/<id>/new and /old,
        // so the merge, transaction, GUI and Windows file handling run without a ROM.
        say("repair preview: TEST FIXTURE mode, " + utf8(hooks.fixture));
        for (const auto& [key, folders] : roster.by_id) {
            if (!key.starts_with("hulkamania64_beta2_")) continue;
            ++reviewed;
            RepairCandidate c{key, key, nullptr, folders};
            try { c.name = value_at(plan->json(folders.front() / "wrestler.json"), "name").get<std::string>(); } catch (...) {}
            candidates.push_back(std::move(c));
        }
    } else {
        image = hulkamania_beta2_image(roms, rom_file);
        if (!image) {
            say("repair preview: no verified Hulkamania 64 Beta 2 ROM");
            fail("Onarım için doğrulanmış Hulkamania 64 - Beta 2 Release ROM'u gerekli. ROM'u oyunun roms klasörüne koyun "
                 "veya \"Kaynak ROM seç…\" ile seçin.");
        }
        say("repair preview: Hulkamania 64 Beta 2 ROM verified (SHA-256 match)");
        if (!roms.rom("nomercy")) fail("Yerel WWF No Mercy USA Rev 1 ROM'u gerekli (oyunun roms klasöründe).");
        say("repair preview: WWF No Mercy ROM found");
        rom = std::make_unique<HulkamaniaBeta2Rom>(*image);
        for (const auto& record : rom->roster()) {
            if (!installable(rom->role(record))) continue;
            ++reviewed;
            const auto id = rom->id(record);
            const auto location = roster.by_id.find(roster_id(id));
            if (location == roster.by_id.end()) continue;
            std::string name, short_name;
            wm_names(record.raw_name, name, short_name);
            candidates.push_back({id, saturday_night_text(name), &record, location->second});
        }
    }
    const size_t installed = candidates.size();
    const std::set<std::string> wanted(ids.begin(), ids.end());
    for (const auto& id : wanted)
        if (std::none_of(candidates.begin(), candidates.end(), [&](const RepairCandidate& c) { return c.id == id; }))
            fail("Seçilen güreşçi kurulu bir Hulkamania 64 güreşçisi değil: %s", id.c_str());
    if (!wanted.empty())
        std::erase_if(candidates, [&](const RepairCandidate& c) { return !wanted.contains(c.id); });
    say(strf("repair preview: %zu installed Hulkamania wrestlers, %zu to check", installed, candidates.size()));
    for (const auto& c : candidates) say("  selected " + c.id + " " + c.name);

    const auto data = plan->root / "firstrun" / "romimport";
    std::unique_ptr<SourceAdapter> fresh_writer, old_writer;
    ojson rows = ojson::array();
    size_t index = 0;
    const auto report = [&](const RepairCandidate& c, const char* phase) {
        if (!hooks.progress) return;
        const ojson event = {{"phase", phase}, {"id", c.id}, {"name", c.name}, {"done", index}, {"total", candidates.size()}};
        if (!hooks.progress(event)) {
            say("repair preview: cancelled by the user (nothing was changed)");
            fail("Onarım taraması durduruldu. Hiçbir dosya değiştirilmedi.");
        }
    };
    for (const auto& c : candidates) {
        ojson row = {{"id", c.id}, {"name", c.name}, {"pack", HULKAMANIA_BETA2_GAME},
            {"profile", "Original ROM Accurate"}, {"fields", ojson::array()}};
        const auto checkpoint = plan->changes.size();
        say(strf("[%zu/%zu] %s %s: start", index + 1, candidates.size(), c.id.c_str(), c.name.c_str()));
        try {
            if (c.folders.size() != 1) fail("Kalıcı güreşçi kimliği birden fazla klasörde var.");
            const auto& folder = c.folders.front();
            row["path"] = utf8(folder);
            const auto record = plan->json(folder / "wrestler.json");
            if (fixture ? value_at(value_at(record, "source"), "game") != HULKAMANIA_BETA2_TITLE
                        : !verified_origin(record, *c.record, HULKAMANIA_BETA2_GAME, HULKAMANIA_BETA2_TITLE))
                fail("Kaynak ROM ve güreşçi kimliği doğrulanamadı.");
            TempFolder temp;
            const auto fresh = temp.path() / "new", old = temp.path() / "old";
            fs::create_directories(fresh);
            fs::create_directories(old);
            report(c, "convert");
            if (fixture) {
                copy_tree(hooks.fixture / c.id / "new", fresh);
                report(c, "convert_earlier");
                copy_tree(hooks.fixture / c.id / "old", old);
            } else {
                if (!fresh_writer) fresh_writer = hulkamania_beta2_writer(roms, data, image, false);
                fresh_writer->write(c.id, fresh, PolishProfile::original);
                say("    corrected conversion written to staging (4 attires)");
                report(c, "convert_earlier");
                if (!old_writer) old_writer = hulkamania_beta2_writer(roms, data, image, true);
                old_writer->write(c.id, old, PolishProfile::original);
                say("    earlier-build conversion regenerated for comparison");
            }
            report(c, "compare");
            repair_hulkamania_wrestler(*plan, folder, fresh, old, overwrite, row["fields"]);
            const auto masks = override_masks(*plan, folder);
            if (!masks.empty()) {
                row["override_masks"] = masks;
                row["override_note"] = "Kullanıcı dosyaları bu alanları değiştiriyor: " + masks.dump() +
                    " (wrestler.override.json / hd.bin). Onarılan değerler oyunda görünmeyebilir. Bu dosyalar değiştirilmedi.";
            }
            size_t changes = 0, conflicts = 0;
            for (const auto& f : row["fields"]) {
                changes += f.at("status") == "change";
                conflicts += f.at("status") == "conflict";
            }
            say(strf("    compared: %zu updates, %zu conflicts kept, %zu files staged; %s", changes, conflicts,
                     plan->changes.size() - checkpoint, diag::memory().c_str()));
        } catch (const std::exception& e) {
            if (std::string_view(e.what()).starts_with("Onarım taraması durduruldu")) throw;
            plan->changes.resize(checkpoint);
            row["fields"] = ojson::array();
            row["conflict"] = e.what();
            say(std::string("    NOT REPAIRED: ") + e.what());
        }
        rows.push_back(std::move(row));
        ++index;
        if (hooks.progress) hooks.progress({{"phase", "done"}, {"id", c.id}, {"name", c.name}, {"done", index}, {"total", candidates.size()}});
    }
    size_t conflicts = 0, updates = 0;
    for (const auto& row : rows) {
        if (row.contains("conflict")) ++conflicts;
        for (const auto& field : row.at("fields")) {
            if (field.at("status") == "conflict") ++conflicts;
            if (field.at("status") == "change") ++updates;
        }
    }
    ojson files = ojson::array(), details = ojson::array();
    for (const auto& change : plan->changes) {
        files.push_back(utf8(change.path));
        const auto& before = plan->seen.at(change.path);
        details.push_back({{"path", utf8(change.path)},
            {"action", change.remove ? "delete" : before ? "update" : "add"},
            {"installed_sha256", before ? ojson(sha256_hex(*before)) : ojson(nullptr)},
            {"corrected_sha256", change.remove ? ojson(nullptr) : ojson(sha256_hex(change.bytes))}});
    }
    say(strf("repair preview: done: %zu files, %zu updates, %zu conflicts", plan->changes.size(), updates, conflicts));
    return {{{"status", plan->changes.empty() ? "unchanged" : "preview"}, {"kind", "hulkamania_repair"},
        {"preview_id", preview_hash(*plan)}, {"files", plan->changes.size()}, {"paths", std::move(files)},
        {"file_changes", std::move(details)},
        {"packs", ojson::array({{{"source", HULKAMANIA_BETA2_TITLE}, {"profile", "Original ROM Accurate"},
                                 {"source_roster", reviewed}, {"installed", installed}}})},
        {"field_updates", updates}, {"conflicts", conflicts}, {"overwrite_conflicts", overwrite},
        {"test_fixture", fixture}, {"wrestlers", std::move(rows)}}, plan};
}

ojson apply_roster_polish(const PolishPreview& preview) {
    if (!preview.files) fail("Önizleme oluşturulmadı.");
    const auto& plan = *preview.files;
    detail::InstallationLock lock(plan.root);
    ensure_game_closed(plan.root);
    const Handle game(CreateFileW((plan.root / "Ultimate No Mercy.exe").c_str(), GENERIC_READ, 0, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (game.h == INVALID_HANDLE_VALUE) fail("Oyun kapatılamadı veya çalışıyor. Güncelleme durduruldu.");
    if (pending(plan.root) != plan.recovery || preview_hash(plan) != preview.report.at("preview_id"))
        fail("Yedek durumu değişti. Önizlemeyi yeniden oluşturun.");
    if (plan.recovery) return rollback(plan.root, *plan.recovery);
    if (plan.restore) {
        if (last_completed(plan.root) != plan.restore) fail("Son yedek değişti. Geri alma önizlemesini yenileyin.");
        for (const auto& [path, bytes] : plan.seen)
            if (read_snapshot(plan.root, path) != bytes) fail("Geri alma önizlemesinden sonra dosya değişti: %s", utf8(path).c_str());
        durable_new(plan.root / *plan.restore / "rollback-requested", Bytes{'1'});
        return rollback(plan.root, *plan.restore);
    }
    auto result = write_transaction(plan, plan.kind.c_str());
    result["preview"] = preview.report;
    if (result.at("status") == "applied") {
        ojson written = ojson::array();
        for (const auto& row : preview.report.at("wrestlers")) {
            for (auto field : row.at("fields")) {
                if (field.at("status") != "change") continue;
                field["id"] = row.at("id");
                field["status"] = "applied";
                written.push_back(std::move(field));
            }
        }
        result["applied_fields"] = std::move(written);
        result["readback_verified"] = true;
    }
    return result;
}

void detail::check_game_closed(const fs::path& root) { ensure_game_closed(root); }
void detail::check_no_pending_polish(const fs::path& root) {
    if (pending(root)) fail("İçe aktarmadan önce yarım kalmış rötuş işlemini geri alın.");
}

namespace {
ojson add_wm_hack_rivals(const fs::path& root, const WmHackRom& source, const fs::path& file, const char* owner) {
    PolishFiles plan;
    plan.root = root;
    if (pending(root)) return {{"status", "recovery_required"}};
    ensure_game_closed(root);
    plan.items = inventory(root);
    const auto installed = discover(plan);
    const auto& records = source.roster();
    std::map<int, std::string> ids;
    for (const auto& wrestler : records)
        if (installable(source.role(wrestler))) ids.emplace(wrestler.id, source.id(wrestler));
    std::map<std::string, ojson> relations;
    Emu emu(source.ram_image(), true);
    for (const auto& wrestler : records) {
        const auto id = ids.find(wrestler.id);
        if (id == ids.end()) continue;
        const auto found = installed.by_id.find(roster_id(id->second));
        if (found == installed.by_id.end() || found->second.size() != 1 ||
            !verified_origin(plan.json(found->second.front() / "wrestler.json"), wrestler, source.game(), source.title())) continue;
        const auto decoded = wm_unpack_moves(emu, source.file(wrestler.moves), source.file(wrestler.abilities), 2'000'000);
        relations.emplace(id->second, saturday_night_relations(decoded.second, ids));
    }
    auto report = plan_rivals(plan, installed, relations, file, owner, source.game());
    report["write"] = write_transaction(plan, "relationships");
    return report;
}
} // namespace

ojson detail::add_saturday_night_rivals(const fs::path& root, Roms& roms) {
    const auto image = roms.rom(SATURDAY_NIGHT_GAME);
    if (!image) return {{"status", "skipped"}};
    return add_wm_hack_rivals(root, SaturdayNightRom(*image), rival_path, "saturday_night_importer");
}

ojson detail::add_monday_night_raw_rivals(const fs::path& root, Roms& roms) {
    const auto image = roms.rom(MONDAY_NIGHT_RAW_GAME);
    if (!image) return {{"status", "skipped"}};
    return add_wm_hack_rivals(root, MondayNightRawRom(*image), "wrestlers/Monday Night Raw Rivalries/rivals.json",
                             "monday_night_raw_importer");
}

ojson detail::add_ecw_house_party_rivals(const fs::path& root, Roms& roms) {
    const auto image = roms.rom(ECW_HOUSE_PARTY_GAME);
    if (!image) return {{"status", "skipped"}};
    return add_wm_hack_rivals(root, EcwHousePartyRom(*image), "wrestlers/ECW House Party Rivalries/rivals.json",
                             "ecw_house_party_importer");
}

} // namespace importer

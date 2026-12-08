#define NOMINMAX
#include "importer_install.h"
#include "monday_night_raw_rom.h"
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
const fs::path backups = ".unm-saturday-night-backups";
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

std::optional<fs::path> pending(const fs::path& root) {
    auto dir = root / backups;
    if (!fs::exists(dir)) return {};
    if (GetFileAttributesW(dir.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
        fail("Yedek dizini başka bir konuma yönlendiriliyor.");
    std::optional<fs::path> result;
    for (const auto& entry : fs::directory_iterator(dir)) {
        const auto folder = entry.path().lexically_relative(root);
        if (!entry.is_directory() || (GetFileAttributesW(entry.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (!fs::exists(entry.path() / "journal.json") || fs::exists(entry.path() / "complete") ||
            fs::exists(entry.path() / "rolled-back")) continue;
        if (result) fail("Birden fazla yarım kalmış güncelleme bulundu.");
        result = folder;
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
};
} // namespace

struct PolishFiles {
    fs::path root;
    Inventory items;
    std::optional<fs::path> recovery;
    std::map<fs::path, Snapshot> seen;
    std::vector<Change> changes;

    const Snapshot& observe(const fs::path& p) {
        const auto it = seen.find(p);
        if (it != seen.end()) return it->second;
        return seen.emplace(p, read_snapshot(root, p)).first->second;
    }
    ojson json(const fs::path& p) { return json_of(observe(p), p); }
    void stage(const fs::path& p, Bytes bytes) {
        const auto& old = observe(p);
        if (!old || bytes != *old) changes.push_back({p, std::move(bytes)});
    }
    void stage_json(const fs::path& p, const ojson& value, const ojson& original) {
        if (!same_json(value, original)) stage(p, json_bytes(value));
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
    if (!MoveFileExW(scratch.c_str(), (root / relative).c_str(), MOVEFILE_WRITE_THROUGH |
        (old ? MOVEFILE_REPLACE_EXISTING : 0))) fail("Dosya güncellenemedi: %s (%lu)", utf8(relative).c_str(), GetLastError());
}

fs::path tx_scratch(const fs::path& tx) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    return tx / strf("write-%lu-%lld.tmp", GetCurrentProcessId(), static_cast<long long>(ticks));
}

ojson rollback(const fs::path& root, const fs::path& relative) {
    const auto tx = root / relative;
    const auto journal = json_of(read_snapshot(root, relative / "journal.json"), relative / "journal.json");
    if (journal.at("version") != 1 || !journal.at("files").is_array()) fail("Yedek günlüğü geçersiz.");
    ojson conflicts = ojson::array();
    const auto& entries = journal.at("files");
    for (size_t i = entries.size(); i-- > 0;) {
        const auto& row = entries[i];
        const auto path = fs::u8path(row.at("path").get<std::string>());
        if (path.empty() || *path.begin() != "wrestlers") fail("Yedek günlüğü desteklenmeyen bir yolu içeriyor.");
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
            conflicts.push_back({ {"path", utf8(path)}, {"message", e.what()} });
        }
    }
    if (conflicts.empty()) durable_new(tx / "rolled-back", Bytes{'1'});
    return { {"status", conflicts.empty() ? "rolled_back" : "recovery_conflict"},
        {"backup", utf8(relative)}, {"conflicts", conflicts} };
}

ojson write_transaction(const PolishFiles& plan) {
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
        durable_new(tx / (std::to_string(i) + ".after"), change.bytes);
        entries.push_back({{"path", utf8(change.path)}, {"before", before ? ojson(sha256_hex(*before)) : ojson(nullptr)},
            {"after", sha256_hex(change.bytes)}});
    }
    durable_new(tx / "journal.tmp", json_bytes({{"version", 1}, {"files", entries}}));
    if (!MoveFileExW((tx / "journal.tmp").c_str(), (tx / "journal.json").c_str(), MOVEFILE_WRITE_THROUGH))
        fail("Yedek günlüğü etkinleştirilemedi.");
    try {
        for (const auto& change : plan.changes)
            publish_file(plan.root, change.path, tx_scratch(tx), plan.seen.at(change.path), change.bytes);
        durable_new(tx / "complete.tmp", Bytes{'1'});
        if (!MoveFileExW((tx / "complete.tmp").c_str(), (tx / "complete").c_str(), MOVEFILE_WRITE_THROUGH))
            fail("Güncelleme tamamlandı işareti kaydedilemedi.");
    } catch (const std::exception& e) {
        auto result = rollback(plan.root, relative);
        result["error"] = e.what();
        return result;
    }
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

void plan_wrestler(PolishFiles& plan, const fs::path& folder, const WmRecord& record, SaturdayNightMoveConverter& codec,
                   const SaturdayNightMoves& before, const SaturdayNightMoves& after, ojson& row) {
    const auto wrestler_path = folder / "wrestler.json";
    auto wrestler = plan.json(wrestler_path);
    const auto original = wrestler;
    const auto override = plan.json(folder / "wrestler.override.json");
    const auto hex = wrestler.at("moveset").get<std::string>();
    const auto old_unpacked = codec.unpack(before.packed_hex);
    const auto new_unpacked = codec.unpack(after.packed_hex);
    const auto current = codec.unpack(hex);
    auto desired = current;
    const bool packed_owned = !override.contains("moveset") && current.second[0] == old_unpacked.second[0];
    auto& changes = row["fields"];

    unsigned fixes = 0;
    const auto ability = [&](int field, const char* label, unsigned bit, bool dependencies) {
        if (old_unpacked.second[field] == new_unpacked.second[field]) return;
        if (three_way(old_unpacked.second[field], new_unpacked.second[field], current.second[field], label, changes,
            packed_owned && dependencies)) {
            desired.second[field] = new_unpacked.second[field];
            fixes |= bit;
        }
    };
    ability(1, "Stance / yetenek 1", SN_STANCE, true);

    const auto& signature = after.review.at("moves");
    const int secondary = new_unpacked.second[48];
    if (!signature.empty() || secondary) {
        MoveFiles moves(plan, folder, before, after);
        if (!signature.empty()) {
            const auto main = signature[0].at("target_slots")[0].get<int>();
            const auto variant = signature[0].at("target_slots")[1].get<int>();
            const bool slot_owned = packed_owned &&
                (current.first[main] == old_unpacked.first[main] || current.first[main] == new_unpacked.first[main]) &&
                moves.safe_to_replace(main) && moves.safe_to_replace(variant);
            const auto disposition = !slot_owned ? "conflict" :
                (moves.matches(main, after) && moves.matches(variant, after) && current.first[main] == new_unpacked.first[main]
                    ? "already" : "change");
            const std::string name = record.id == 0x0301 ? "Spinebuster" : "Arm Dragon Screw";
            changes.push_back(origin_edit(name + " / maç yuvaları " + std::to_string(main) + "/" + std::to_string(variant),
                ojson::array({moves.slot(main), moves.slot(variant)}),
                ojson::array({after.slots.at("slots")[main], after.slots.at("slots")[variant]}), disposition));
            changes.push_back(origin_edit(name + " / Edit Mode yuvası " + std::to_string(main),
                slot_json(current.first[main]), slot_json(new_unpacked.first[main]), disposition));
            if (slot_owned) {
                moves.replace(main);
                moves.replace(variant);
                desired.first[main] = new_unpacked.first[main];
                fixes |= SN_SIGNATURE_MOVES;
            }
        }
        const bool cpu_dependencies = secondary > 0 && moves.matches(secondary, after) &&
            desired.first[secondary] == new_unpacked.first[secondary];
        ability(48, "CPU ikinci tercih / yetenek 48", SN_CPU, cpu_dependencies);
        moves.stage();
    }

    wrestler["moveset"] = codec.patch(hex, current, desired);
    plan.stage_json(wrestler_path, wrestler, original);

    const auto actual_subset = (fixes != 0 && fixes != SN_ALL_FIXES) ? std::optional(codec.convert(record, fixes)) : std::nullopt;
    const auto& effective = fixes == 0 && old_unpacked != new_unpacked ? before : (actual_subset ? *actual_subset : after);
    row["before"] = coverage(before);
    row["after"] = coverage(effective);

    const auto report_path = folder / "conversion.json";
    auto report = plan.json(report_path);
    const auto original_report = report;
    if (!report.is_object() || report.value("id", "") != saturday_night_id(record) ||
        report.value("source_sha256", "") != game_info(SATURDAY_NIGHT_GAME)->sha256 || !report.contains("moveset")) {
        row["fields"].push_back(origin_edit("conversion.json", nullptr, nullptr, "conflict"));
        return;
    }
    const auto history = value_at(report, "saturday_night_polish");
    const auto report_hash = sha256_hex(json_bytes(report["moveset"]));
    const bool known_report = same_json(report["moveset"], before.report) || same_json(report["moveset"], after.report) ||
        (history.is_object() && history.value("report_sha256", "") == report_hash);
    if (!known_report || (!history.is_null() && (!history.is_object() || history.value("schema", 0) != 1))) {
        row["fields"].push_back(origin_edit("conversion.json", nullptr, nullptr, "conflict"));
        return;
    }
    report["moveset"] = effective.report;
    report["saturday_night_polish"] = {
        {"schema", 1}, {"source_review", effective.review}, {"baseline", row["before"]}, {"converted", row["after"]},
        {"installed_stance", desired.second[1]}, {"installed_cpu_secondary", desired.second[48]},
        {"report_sha256", sha256_hex(json_bytes(report["moveset"]))}
    };
    plan.stage_json(report_path, report, original_report);
    if (!same_json(original_report, report))
        row["fields"].push_back(origin_edit("conversion.json / kapsam", value_at(original_report, "saturday_night_polish").is_null() ?
            ojson("478e1a5") : value_at(value_at(original_report, "saturday_night_polish"), "converted"),
            row["after"], "change"));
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
    if (plan.recovery) {
        const auto journal = read_snapshot(plan.root, *plan.recovery / "journal.json");
        if (!journal) fail("Yedek günlüğü artık yerinde değil.");
        items.push_back({utf8(*plan.recovery), sha256_hex(*journal)});
    } else {
        for (const auto& [path, bytes] : plan.seen)
            items.push_back({utf8(path), bytes ? ojson(sha256_hex(*bytes)) : ojson(nullptr)});
        for (const auto& change : plan.changes) items.push_back({utf8(change.path), sha256_hex(change.bytes)});
    }
    return sha256_hex(json_bytes(items));
}
} // namespace

PolishPreview preview_saturday_night_polish(const fs::path& game) {
    auto plan = std::make_shared<PolishFiles>();
    plan->root = fs::canonical(detail::installation(game));
    ensure_game_closed(plan->root);
    if ((plan->recovery = pending(plan->root)))
        return {{{"status", "recovery_required"}, {"backup", utf8(*plan->recovery)}, {"preview_id", preview_hash(*plan)}}, plan};

    Roms roms(plan->root / "roms");
    const auto image = roms.rom(SATURDAY_NIGHT_GAME);
    if (!image || !roms.rom("nomercy"))
        fail("Rötuş önizlemesi için yerel Saturday Night USA v1.0 ve No Mercy USA Rev 1 ROM'ları gerekiyor.");
    const SaturdayNightRom source(*image);
    SaturdayNightMoveConverter codec(roms, plan->root / "firstrun/romimport", source);
    plan->items = inventory(plan->root);
    const auto roster = discover(*plan);
    ojson rows = ojson::array();
    std::map<std::string, ojson> relations;
    for (const auto& record : source.roster()) {
        if (!record.moves || !record.abilities) continue;
        const auto id = saturday_night_id(record);
        const auto location = roster.by_id.find(roster_id(id));
        if (location == roster.by_id.end()) continue;
        std::string name, short_name;
        wm_names(record.raw_name, name, short_name);
        ojson row = {{"id", id}, {"name", saturday_night_text(name)}, {"fields", ojson::array()}};
        const auto checkpoint = plan->changes.size();
        try {
            if (location->second.size() != 1) fail("Kalıcı güreşçi kimliği birden fazla klasörde var.");
            const auto& folder = location->second.front();
            if (!verified_origin(plan->json(folder / "wrestler.json"), record)) fail("Kaynak ROM ve güreşçi kimliği doğrulanamadı.");
            const auto before = codec.convert(record, 0);
            const auto after = codec.convert(record);
            relations.emplace(id, after.review.at("relations"));
            row["path"] = utf8(folder);
            plan_wrestler(*plan, folder, record, codec, before, after, row);
        } catch (const std::exception& e) {
            plan->changes.resize(checkpoint);
            row["conflict"] = e.what();
        }
        rows.push_back(std::move(row));
    }
    ojson rivalry;
    try { rivalry = plan_rivals(*plan, roster, relations); }
    catch (const std::exception& e) { rivalry = {{"conflict", e.what()}, {"pairs", ojson::array()}}; }
    return {{{"status", plan->changes.empty() ? "unchanged" : "preview"},
        {"preview_id", preview_hash(*plan)}, {"files", plan->changes.size()},
        {"wrestlers", std::move(rows)}, {"relationships", std::move(rivalry)}}, plan};
}

ojson apply_saturday_night_polish(const PolishPreview& preview) {
    if (!preview.files) fail("Önizleme oluşturulmadı.");
    const auto& plan = *preview.files;
    detail::InstallationLock lock(plan.root);
    ensure_game_closed(plan.root);
    // Keep the executable closed throughout the file transaction. Windows will
    // refuse a new process that needs a conflicting open of this executable.
    const Handle game(CreateFileW((plan.root / "Ultimate No Mercy.exe").c_str(), GENERIC_READ, 0, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (game.h == INVALID_HANDLE_VALUE) fail("Oyun kapatılamadı veya çalışıyor. Güncelleme durduruldu.");
    if (pending(plan.root) != plan.recovery || preview_hash(plan) != preview.report.at("preview_id"))
        fail("Yedek durumu değişti. Önizlemeyi yeniden oluşturun.");
    if (plan.recovery) return rollback(plan.root, *plan.recovery);
    auto result = write_transaction(plan);
    result["preview"] = preview.report;
    return result;
}

void detail::check_game_closed(const fs::path& root) { ensure_game_closed(root); }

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
    report["write"] = write_transaction(plan);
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

} // namespace importer

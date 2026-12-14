// Append-only transactions: existing arenas and game files are never replaced.
// A rollback moves an unmodified, owned directory into the transaction backup.
#define NOMINMAX
#include "ecw_arenas.h"
#ifdef _WIN32
#include "importer_install.h"
#endif
#include <algorithm>
#include <chrono>
#include <cstdlib>

namespace importer::arenas {
using namespace ri;
namespace {
constexpr char HISTORY[] = ".unm-arena-history";
constexpr char PREFIX[] = "ecw_house_party_sk_v1_2_arena_";
constexpr size_t CAPACITY = 256 - 23;
using Hashes = std::map<std::string, std::string>;

void safe(const fs::path &p) {
    if (fs::is_symlink(fs::symlink_status(p)))
        fail("Bağlantılı arena yolları desteklenmiyor.");
#ifdef _WIN32
    DWORD attr = GetFileAttributesW(p.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        fail("Bağlantılı arena yolları desteklenmiyor.");
#endif
}
bool present(const fs::path &p) {
    safe(p);
    return fs::exists(p);
}
void directory(const fs::path &p) {
    safe(p);
    if (!fs::create_directory(p) && !fs::is_directory(p))
        fail("Klasör oluşturulamadı.");
}
void closed(const fs::path &root) {
    if (!fs::is_regular_file(root / "Ultimate No Mercy.exe"))
        fail("Oyun klasörü geçersiz.");
#ifdef _WIN32
    detail::check_game_closed(root);
    detail::check_no_pending_polish(root);
#endif
}
#ifdef _WIN32
using detail::InstallationLock;
#elif defined(UNM_ARENA_FIXTURE)
// Only for isolated, non-Windows fixture tests.
struct InstallationLock {
    fs::path lock;
    explicit InstallationLock(const fs::path &root) : lock(root / ".unm-roster-import.lock") {
        if (!fs::create_directory(lock))
            fail("Installation locked");
    }
    ~InstallationLock() {
        std::error_code ec;
        fs::remove(lock, ec);
    }
};
#else
#error Build the installer on Windows x64
#endif
ojson metadata(const fs::path &file) {
    safe(file);
    Bytes b;
    if (!read_file_if(file, b, 2 << 20))
        fail("Arena kaydı okunamadı.");
    auto j = ojson::parse(std::string(b.begin(), b.end()), nullptr, false);
    if (!j.is_object())
        fail("Geçersiz arena kaydı. Mevcut dosyalar korundu.");
    return j;
}
std::string fold(std::string s) {
    for (auto &c : s)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return s;
}
struct Inventory {
    size_t count = 0;
    std::string prefix = "zz_";
    std::set<std::string> ids, names, pack_stamps;
    explicit Inventory(const fs::path &root) {
        const auto arenas = root / "arenas";
        if (!present(arenas))
            return;
        for (const auto &dir : fs::directory_iterator(arenas)) {
            const auto file = dir.path().filename();
            if (file.native()[0] == '_')
                continue;
            safe(dir.path());
            if (!dir.is_directory())
                continue;
            ++count;
            // Append after existing folders so saved numeric references don't move.
            if (file >= fs::path(prefix)) {
                auto n = file.native().find_first_not_of('z');
                if (n == file.native().npos)
                    n = file.native().size();
                prefix = std::string(n + 1, 'z') + "_";
                if (file >= fs::path(prefix))
                    prefix = "~" + prefix;
            }
            const auto p = dir.path() / "arena.json";
            if (!present(p))
                continue;
            const auto j = metadata(p);
            if (j.contains("source_id") && j.at("source_id").is_string() &&
                fold(j.at("source_id").get<std::string>()).starts_with(PREFIX))
                pack_stamps.insert(j.value("pack", std::string{}));
            for (auto key : {"source_id", "id"})
                if (j.contains(key) && j.at(key).is_string())
                    ids.insert(fold(j.at(key).get<std::string>()));
            if (j.contains("name") && j.at("name").is_string())
                names.insert(fold(j.at("name").get<std::string>()));
        }
    }
};

fs::path latest(const fs::path &root) {
    auto history = root / HISTORY;
    if (!present(history))
        return {};
    fs::path last;
    for (auto &d : fs::directory_iterator(history)) {
        if (!d.path().filename().native().starts_with(fs::path("txn-").native()))
            continue;
        safe(d.path());
        for (auto name : {"pending.json", "undoing.json", "complete.json"}) {
            auto p = d.path() / name;
            if (!present(p))
                continue;
            if (p.filename() != "complete.json")
                return p;
            if (p > last)
                last = p;
        }
    }
    return last;
}
void move_new(const fs::path &from, const fs::path &to) {
    safe(from);
    if (present(to))
        fail("Hedef zaten var. Mevcut dosya korundu.");
#ifdef _WIN32
    if (!MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
        fail("Arena yayımlanamadı (%lu).", GetLastError());
#else
    fs::rename(from, to);
#endif
}
Hashes hashes(const fs::path &folder) {
    safe(folder);
    Hashes result;
    for (auto &f : fs::recursive_directory_iterator(folder)) {
        safe(f.path());
        auto rel = f.path().lexically_relative(folder);
        if (rel == "files" && f.is_directory())
            continue;
        if (!f.is_regular_file() || (rel != "arena.json" && rel != "label.bin" && rel.parent_path() != "files"))
            fail("Klasöre yeni içerik eklenmiş. Otomatik işlem durduruldu.");
        Bytes b;
        if (!read_file_if(f.path(), b, 4 << 20))
            fail("Arena dosyası okunamadı.");
        result[rel.generic_string()] = sha256_hex(b);
    }
    return result;
}
void rollback(const fs::path &root, fs::path log) {
    auto txn = log.parent_path(), base = root / "arenas";
    safe(base);
    safe(txn / "backup");
    safe(txn / "stage");
    const auto manifest = metadata(log);
    if (manifest.at("transaction") != txn.filename().string())
        fail("İşlem kimliği geçersiz.");
    std::vector<fs::path> owned;
    const auto &rows = manifest.at("created");
    if (!rows.is_array() || rows.empty() || rows.size() > 7)
        fail("Geçersiz işlem listesi.");
    for (const auto &r : rows) {
        auto id = r.at("source_id").get<std::string>(), name = r.at("folder").get<std::string>();
        if (!id.starts_with(PREFIX) || id.size() != sizeof(PREFIX) + 1 || id[id.size() - 2] != '0' ||
            id.back() < '0' || id.back() > '6' || !name.ends_with("_" + id) ||
            name.substr(0, name.size() - id.size() - 1).find_first_not_of("~z") != std::string::npos)
            fail("İşlem yolu geçersiz.");
        auto dir = base / name;
        if (!present(dir)) {
            if (log.filename() == "pending.json" ||
                (log.filename() == "undoing.json" && present(txn / "backup" / name)))
                continue;
            fail("Arena taşınmış. Geri alma durduruldu.");
        }
        if (log.filename() == "pending.json" && present(txn / "stage" / name))
            continue;
        if (hashes(dir) != r.at("sha256").get<Hashes>())
            fail("Arena düzenlenmiş. Dosyalar korundu.");
        auto j = metadata(dir / "arena.json");
        if (j.at("source_id") != id || j.at("transaction") != manifest.at("transaction"))
            fail("Klasör bu işleme ait değil.");
        owned.push_back(dir);
    }
    closed(root);
    directory(txn / "backup");
    if (log.filename() == "complete.json") {
        move_new(log, txn / "undoing.json");
        log = txn / "undoing.json";
    }
    for (auto &dir : owned)
        move_new(dir, txn / "backup" / dir.filename());
    move_new(log, txn / "reverted.json");
}
} // namespace

fs::path last_report(const fs::path &game) { return latest(fs::canonical(game)); }

void check_inventory(Catalog &c) {
    Inventory inv(c.root);
    for (auto &v : c.rows) {
        v.installed = inv.ids.count(v.id);
        if (!v.installed && inv.names.count(fold(v.name)))
            v.conflict = true;
    }
    if (!c.pack.empty() && !inv.pack_stamps.empty() && inv.pack_stamps != std::set<std::string>{c.pack})
        c.warning = "Önceki ECW arenaları farklı oyun paketine ait. Oyunu açmadan önce aktarımları geri alın.";
    auto log = latest(c.root);
    if (!log.empty() && log.filename() != "complete.json")
        c.warning = "Bekleyen arena işlemi var. Önce Son aktarımı geri al düğmesini kullanın.";
}

ojson review(const Catalog &c, const Selection &selected) {
    auto rows = ojson::array();
    size_t existing = 0, conflict = 0, chosen = 0;
    uint64_t bytes = 0;
    for (const auto &v : c.rows) {
        bool pick = selected.count(v.id);
        existing += v.installed;
        conflict += v.conflict;
        if (pick && (v.installed || v.conflict))
            fail("Mevcut veya çakışan arena seçilemez.");
        if (pick) {
            ++chosen;
            bytes += v.size() + 128;
        }
        auto row = v.details;
        row["installed"] = v.installed;
        row["conflict"] = v.conflict;
        row["selected"] = pick;
        rows.push_back(std::move(row));
    }
    if (chosen != selected.size())
        fail("Bilinmeyen arena kimliği.");
    if (chosen && Inventory(c.root).count + chosen > CAPACITY)
        fail("233 harici arena sınırı aşılacak.");
    return {{"discovered", c.rows.size()},
            {"full", 0},
            {"geometry_and_texture", c.rows.size()},
            {"unsupported", 0},
            {"installed", existing},
            {"conflicts", conflict},
            {"selected", chosen},
            {"estimated_bytes", bytes},
            {"ready", c.warning.empty()},
            {"warning", c.warning},
            {"arenas", rows}};
}

ojson install(const Catalog &c, const Selection &selected) {
    if (selected.empty() || !c.warning.empty())
        fail("Kurulabilecek arena seçilmedi veya koşullar eksik.");
    InstallationLock lock(c.root);
    closed(c.root);
    auto log = latest(c.root);
    if (!log.empty() && log.filename() != "complete.json")
        fail("Önce bekleyen arena işlemini geri alın.");
    auto report = review(c, selected);
    verify_pack(c);
    Inventory inv(c.root);
    if (!inv.pack_stamps.empty() && inv.pack_stamps != std::set<std::string>{c.pack})
        fail("ECW kurulum kaydı değişti. Yeniden tarayın.");
    auto base = c.root / "arenas", history = c.root / HISTORY;
    if (fs::space(c.root).available < report.at("estimated_bytes").get<uint64_t>() + (12u << 20))
        fail("Disk alanı yetersiz.");
    directory(base);
    directory(history);
    std::string stamp = "txn-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    auto txn = history / stamp;
    if (!fs::create_directory(txn))
        fail("Yeni işlem açılamadı.");
    directory(txn / "stage");
    report["transaction"] = stamp;
    auto &made = report["created"] = ojson::array();
    for (const auto &v : c.rows)
        if (selected.count(v.id)) {
            if (inv.ids.count(v.id) || inv.names.count(fold(v.name)))
                fail("Arena zaten mevcut. Tekrar tarayın.");
            const auto name = inv.prefix + v.id;
            if (present(base / name))
                fail("Arena klasörü zaten var.");
            for (const auto &d : fs::directory_iterator(base))
                if (d.is_directory() && d.path().filename().native()[0] != '_' &&
                    d.path().filename() >= fs::path(name))
                    fail("Önceki arena numaraları korunamadı. İşlem durduruldu.");
            const auto dir = txn / "stage" / name;
            directory(dir);
            Hashes expected;
            for (const auto &[rel, b] : v.files) {
                if (rel == "arena.json")
                    continue;
                write_new_file(dir / rel, b);
                expected[rel] = sha256_hex(b);
            }
            auto j = v.details;
            j["transaction"] = stamp;
            auto s = j.dump(2) + "\n";
            write_new_file(dir / "arena.json", s);
            expected["arena.json"] = sha256_hex(Bytes(s.begin(), s.end()));
            if (hashes(dir) != expected)
                fail("Geçici arena dosyaları doğrulanamadı.");
            made.push_back({{"source_id", v.id}, {"folder", name}, {"sha256", expected}});
        }
    const auto pending = txn / "pending.json";
    write_new_file(txn / "prepared.json", report.dump(2) + "\n");
    move_new(txn / "prepared.json", pending);
    if (metadata(pending) != report)
        fail("İşlem kaydı doğrulanamadı.");
    try {
        for (const auto &r : made) {
            closed(c.root);
            auto name = r.at("folder").get<std::string>();
            move_new(txn / "stage" / name, base / name);
#ifdef UNM_ARENA_FIXTURE
            if (std::getenv("UNM_FIXTURE_FAIL_AFTER_FIRST"))
                fail("Simulated publication failure");
#endif
        }
        move_new(pending, txn / "complete.json");
    } catch (...) {
        rollback(c.root, pending);
        throw;
    }
    return report;
}

ojson undo(const fs::path &game) {
    auto root = fs::canonical(game);
    InstallationLock lock(root);
    closed(root);
    auto log = latest(root);
    if (log.empty())
        fail("Geri alınabilecek arena işlemi bulunamadı.");
    rollback(root, log);
    return {{"reverted", log.parent_path().filename().string()}};
}
} // namespace importer::arenas

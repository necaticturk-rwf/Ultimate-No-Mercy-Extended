// Preview and result text (preview_text.h). Every field is read through text()/count()/list(): none throws.
#include "preview_text.h"
#include <algorithm>

namespace importer {
using ri::ojson;
namespace {
const ojson& member(const ojson& j, const char* key) {
    static const ojson none;
    if (!j.is_object()) return none;
    const auto it = j.find(key);
    return it == j.end() ? none : *it;
}
std::string text(const ojson& j, const char* key) {
    const auto& v = member(j, key);
    if (v.is_string()) return v.get<std::string>();
    if (v.is_null()) return {};
    return v.dump(-1, ' ', false, ojson::error_handler_t::replace);
}
size_t count(const ojson& j, const char* key) {
    const auto& v = member(j, key);
    if (v.is_number_unsigned()) return v.get<size_t>();
    if (v.is_number_integer() && v.get<long long>() >= 0) return size_t(v.get<long long>());
    if (v.is_array()) return v.size();
    return 0;
}
bool flag(const ojson& j, const char* key) {
    const auto& v = member(j, key);
    return v.is_boolean() && v.get<bool>();
}
const ojson& list(const ojson& j, const char* key) {
    static const ojson empty = ojson::array();
    const auto& v = member(j, key);
    return v.is_array() ? v : empty;
}
std::string shown(const ojson& v) { return v.dump(-1, ' ', false, ojson::error_handler_t::replace); }
} // namespace

std::string status_label(const std::string& value) {
    static const std::pair<const char*, const char*> labels[] = {
        {"wrestler", "Güreşçi"}, {"woman", "Kadın güreşçi"}, {"manager", "Menajer"}, {"valet", "Refakatçi"},
        {"partial", "Kısmi başarı"}, {"success", "Aktarıldı"}, {"existing", "Önceden kurulu"}, {"failed", "Başarısız"},
        {"conflict", "Korundu"}, {"change", "Önerilen"}, {"already", "Zaten uygulanmış"}, {"unsupported", "Desteklenmiyor"},
        {"supported", "Uyumlu"}, {"full", "Tam arena"}, {"geometry_texture", "Geometri ve texture"},
        {"texture_only", "Yalnız texture"}, {"edit", "Düzenleme slotu"}, {"restore", "Geri yüklenecek"},
        {"delete", "Silinecek"}, {"applied", "Uygulandı"}};
    for (const auto& [key, label] : labels) if (value == key) return label;
    return value;
}

std::vector<std::string> preview_lines(const ojson& review) {
    std::vector<std::string> out;
    const auto status = text(review, "status");
    if (status == "recovery_required") {
        out.push_back("Yarım kalmış güncelleme. Yedek: " + text(review, "backup"));
        out.push_back("Önce \"Geri almayı onayla\" ile bu güncellemeyi geri alın; yarım kalan bir işlem hiçbir zaman başarılı sayılmaz.");
        return out;
    }
    if (status == "rollback_preview") {
        out.push_back("Yedek · " + text(review, "backup"));
        for (const auto& file : list(review, "paths"))
            out.push_back(status_label(text(file, "status")) + " · " + (file.is_string() ? file.get<std::string>() : text(file, "path")));
        return out;
    }
    if (!review.is_object() || !review.contains("wrestlers")) {
        out.push_back("Geri alınabilecek bir rötuş yedeği bulunamadı.");
        return out;
    }
    const bool repair = text(review, "kind") == "hulkamania_repair";
    out.push_back(std::string(repair ? "Hulkamania 64 onarım önizlemesi · " : "Rötuş önizlemesi · ") +
                  std::to_string(count(review, "files")) + " dosya");
    if (flag(review, "test_fixture")) out.push_back("TEST VERİSİ: bu önizleme ROM'dan değil, test klasöründen üretildi.");
    if (repair)
        out.push_back(std::to_string(count(review, "field_updates")) + " güncelleme · " + std::to_string(count(review, "conflicts")) +
                      (flag(review, "overwrite_conflicts") ? " kullanıcı düzenlemesinin üzerine yazılacak (yedekli)"
                                                           : " kullanıcı düzenlemesi korunacak"));
    for (const auto& group : list(review, "packs")) {
        std::string line = text(group, "source");
        if (const auto profile = text(group, "profile"); !profile.empty()) line += " · " + profile;
        line += " · " + std::to_string(count(group, "installed")) + " kurulu güreşçi";
        out.push_back(line);
    }
    for (const auto& wrestler : list(review, "wrestlers")) {
        const auto& fields = list(wrestler, "fields");
        const bool any = std::any_of(fields.begin(), fields.end(), [&](const ojson& f) { return !repair || text(f, "status") != "already"; });
        if (!any && !wrestler.contains("conflict") && !wrestler.contains("report_conflict") && !wrestler.contains("override_note")) continue;
        out.push_back("");
        out.push_back(text(wrestler, "name").empty() ? text(wrestler, "id") : text(wrestler, "name"));
        if (wrestler.contains("conflict")) out.push_back("  Korundu · " + text(wrestler, "conflict"));
        if (wrestler.contains("report_conflict")) out.push_back("  " + text(wrestler, "report_conflict"));
        if (wrestler.contains("override_note")) out.push_back("  Uyarı · " + text(wrestler, "override_note"));
        for (const auto& field : fields) {
            if (repair && text(field, "status") == "already") continue;
            std::string line = "  " + status_label(text(field, "status")) + " · " + text(field, "field");
            if (field.contains("old") && field.contains("new")) line += "  " + shown(field["old"]) + " → " + shown(field["new"]);
            if (field.contains("note")) line += "  (" + text(field, "note") + ")";
            out.push_back(line);
        }
    }
    if (repair && !list(review, "file_changes").empty()) {
        out.push_back("");
        out.push_back("Değişecek dosyalar (kurulu → düzeltilmiş SHA-256):");
        for (const auto& file : list(review, "file_changes")) {
            const auto before = text(file, "installed_sha256"), after = text(file, "corrected_sha256");
            out.push_back("  " + status_label(text(file, "action")) + " · " + text(file, "path") + "  " +
                          (before.empty() ? "-" : before.substr(0, 12)) + " → " + (after.empty() ? "-" : after.substr(0, 12)));
        }
    }
    return out;
}

std::vector<std::string> result_lines(const ojson& result) {
    std::vector<std::string> out;
    if (result.contains("backup")) { out.push_back(""); out.push_back("Yedek · " + text(result, "backup")); }
    for (const auto& row : list(result, "conflicts")) out.push_back(text(row, "path") + " · " + text(row, "message"));
    if (result.contains("error")) out.push_back(text(result, "error"));
    const auto& applied = list(result, "applied_fields");
    if (!applied.empty()) {
        out.push_back(std::to_string(applied.size()) + " alan uygulandı ve dosyalar yeniden okunarak doğrulandı" +
                      (flag(result, "readback_verified") ? "." : " (okuma doğrulaması yok)."));
        for (const auto& field : applied) out.push_back("  " + text(field, "id") + " · " + text(field, "field"));
    }
    return out;
}

} // namespace importer

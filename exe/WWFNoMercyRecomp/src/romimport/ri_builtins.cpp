// ri_builtins.cpp (allfolders, 2026-11-26): a folder for every built-in Superstar (ri_builtins.h).
#include "ri_builtins.h"
#include "ri_json.h"
#include <algorithm>
#include <ctime>
#include <map>
#include <set>

namespace ri {

using json = nlohmann::json;

namespace {

// The built-in Superstars of each source game, by frozen string ID (mod\gen\roster_ids.json), in roster order. Which game
// each is from is the mod's own rule (mod src\extras.c arcade_ro_needs, and the roster editor's data\builtin_roster.json
// "stock_folder" for No Mercy's 64). The Revenge ports' six second looks ("_b": randy_savage_b ...) have no folder: the user
// dropped them (2026-11-15), and the game keeps them hidden whatever any file says (arcade_wrestlers.cpp DROPPED_LOOKS).
struct Collection {
    const char* game;          // the source ROM (ri_roms names); "nomercy": No Mercy itself, always there
    const char* folder;        // under wrestlers\ (the user's layout of 2026-11-25)
    const char* game_name;     // "source": {"game"} -- as the roster editor's data names his game (aliases.json)
    std::vector<const char*> ids;
};
const std::vector<Collection>& collections() {
    static const std::vector<Collection> C = {
        { "nomercy", "No Mercy", "WWF No Mercy", {
              "the_rock", "steve_austin", "undertaker", "kane", "steven_richards", "mankind", "cactus_jack", "mick_foley", "shawn_michaels",
              "triple_h", "x_pac", "mr_ass", "road_dogg",
              "dean_malenko", "perry_saturn", "eddie_guerrero", "chris_benoit",
              "chris_jericho", "kurt_angle", "tazz", "test", "godfather", "dlo_brown", "val_venis", "ken_shamrock",
              "rikishi", "grand_master_sexay", "scotty_too_hotty", "edge", "christian", "matt_hardy", "jeff_hardy",
              "faarooq", "bradshaw", "d_von_dudley", "buh_buh_ray_dudley", "hardcore_holly", "crash", "big_boss_man", "albert",
              "al_snow", "steve_blackman", "british_bulldog", "mark_henry", "viscera", "andre_the_giant", "bull_buchanan", "essa_rios", "taka_michinoku",
              "chyna", "stephanie_mcmahon", "tori", "terri", "trish_stratus", "lita",
              "ivory", "linda_mcmahon", "the_kat", "mae_young", "ho",
              "vince_mcmahon", "shane_mcmahon", "earl_hebner", "jim_ross" } },
        { "revenge", "Revenge", "WCW/nWo Revenge", {
              "hollywood_hogan", "kevin_nash", "scott_hall", "randy_savage", "mr_perfect", "the_giant", "sting", "lex_luger", "goldberg",
              "rick_steiner", "scott_steiner", "booker_t", "stevie_ray", "rey_mysterio", "roddy_piper", "eric_bischoff",
              "bret_hart", "jim_neidhart" } },
        { "wm2000", "WrestleMania 2000", "WWF WrestleMania 2000", { "jeff_jarrett", "the_blue_meanie" } },
        { "nmplus_v3", "Other/No Mercy Plus", "No Mercy Plus V3", {
              "undertaker_1999", "big_show", "mosh", "thrasher", "pete_gas", "rodney", "joey_abs", "william_regal",
              "gangrel", "tiger_ali_singh", "droz", "mideon", "funaki", "raven" } },
    };
    return C;
}
uint32_t bit_of(const std::string& game) {
    return game == "revenge" ? SRC_REVENGE : game == "wm2000" ? SRC_WM2000 : game == "nmplus_v3" ? SRC_NMPLUS : 0;
}

// The game's string IDs as arcade_wrestlers.cpp clean_id makes them (the same rule, so a folder's "builtin" matches as it does
// in the game).
std::string clean_id(const std::string& s) {
    std::string o;
    for (char c : s) {
        const uint8_t u = uint8_t(c);
        if (u >= 0x80 || isalnum(u) || c == '~') o += char(tolower(u));
        else if (o.empty() || o.back() != '_') o += '_';
    }
    while (!o.empty() && o.back() == '_') o.pop_back();
    while (!o.empty() && o[0] == '_') o.erase(0, 1);
    return o.empty() ? std::string("wrestler") : o;
}
// A JSON number, or a string that is wholly a number ("0x0105", "261"); -1 for anything else (arcade_wrestlers.cpp number_of).
int64_t number_of(const json& v) {
    if (v.is_number_integer()) return v.get<int64_t>();
    if (!v.is_string()) return -1;
    const std::string s = v.get<std::string>();
    if (s.empty()) return -1;
    char* end = nullptr;
    const long long n = strtoll(s.c_str(), &end, 0);
    return end && !*end ? n : -1;
}

// The built-in Superstars that have a folder of their own anywhere in wrestlers\ now, by game number: every wrestler.json
// (folders starting with _ or . skipped with all they hold, as the game skips them; nested wrestlers too) whose "builtin" is
// he (and no "based_on": the game's own test, read_one) or whose "replaces" is he -- either folder IS him in the game.
std::set<uint32_t> who_has_a_folder(const fs::path& root, const std::map<std::string, uint32_t>& number_of_sid) {
    std::set<uint32_t> out;
    std::error_code ec;
    if (!fs::is_directory(root, ec)) return out;
    const auto man = [&](const json& v) -> uint32_t {
        const int64_t n = number_of(v);
        if (n > 0 && n < 0x1000) return uint32_t(n);
        if (!v.is_string()) return 0;
        const auto it = number_of_sid.find(clean_id(v.get<std::string>()));
        return it == number_of_sid.end() ? 0 : it->second;
    };
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
         !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        std::error_code e2;
        if (!it->is_directory(e2)) continue;
        const std::string leaf = it->path().filename().string();
        if (leaf.empty() || leaf[0] == '_' || leaf[0] == '.') { it.disable_recursion_pending(); continue; }
        Bytes b;
        if (!read_file_if(it->path() / "wrestler.json", b)) continue;
        const json j = json::parse(std::string(b.begin(), b.end()), nullptr, false);
        if (!j.is_object()) continue;
        if (j.contains("builtin") && !j.contains("based_on")) if (uint32_t n = man(j["builtin"])) out.insert(n);
        if (j.contains("replaces")) if (uint32_t n = man(j["replaces"])) out.insert(n);
    }
    return out;
}

std::string now_text() {
    std::time_t t = std::time(nullptr);
    char b[32]; std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", std::localtime(&t));
    return b;
}

// His wrestler.json: who he is, and what the folder is for (the player reads "about").
std::string wrestler_json(const Collection& c, const std::string& sid) {
    ojson w = ojson::object();
    w["about"] = std::string("A built-in Superstar of Ultimate No Mercy, from ") + c.game_name + ". This folder IS him: \"builtin\" names "
                 "him, and everything the folder doesn't give is the game's own data, so as it is he plays exactly as before. "
                 "Put theme.mp3 (or .ogg, .flac, .wav) in it for his entrance theme, titantron.mp4 (or another video) for his Titantron. "
                 "Any field a No Mercy wrestler.json has (name, height, music, looks, moveset ...) and a moves.json or photo.bin "
                 "put in here go over his built-in data. Deleting this folder removes him from the game (the game remembers "
                 "writing it); content\\reimport.txt brings him back. To keep him but leave him off the select, hide him in a "
                 "families.json instead (see the wrestlers folder's README.txt).";
    w["id"] = sid;
    w["builtin"] = sid;
    ojson s = ojson::object();
    s["game"] = c.game_name;
    s["made_by"] = "the game's first start: a built-in Superstar's own folder";
    w["source"] = s;
    return py_dumps(w, PyDump{ 1 }) + "\n";
}

// The collection's stock_roster.json with these IDs in it: the list there kept as it is, the new ones added at its end. A file
// there that isn't such a list is left alone (said in the report): the men written stay, they just aren't removed by deleting.
void add_to_stock_list(const fs::path& col, const std::vector<std::string>& ids, std::vector<std::string>& log, std::vector<std::string>& report) {
    const fs::path p = col / "stock_roster.json";
    ojson j = ojson::object();
    Bytes b;
    if (read_file_if(p, b)) {
        j = ojson::parse(std::string(b.begin(), b.end()), nullptr, false);
        if (!j.is_object() || (j.contains("builtin") && !j["builtin"].is_array())) {
            report.push_back(p.parent_path().filename().string() + "\\stock_roster.json isn't a list the game reads: left as it is (deleting a folder there won't remove him)");
            return;
        }
    } else {
        j["about"] = "The built-in Superstars whose folders this collection holds (their frozen IDs). A man listed here whose folder is gone "
                     "anywhere in wrestlers\\ is REMOVED from the game: no box, never drawn at random. Put his folder back (or take "
                     "his ID out of this list) to bring him back. Written by the game's first start; it only ever adds to it.";
    }
    if (!j.contains("builtin")) j["builtin"] = ojson::array();
    std::set<std::string> there;
    for (const auto& x : j["builtin"]) if (x.is_string()) there.insert(clean_id(x.get<std::string>()));
    int added = 0;
    for (const std::string& id : ids) if (there.insert(id).second) { j["builtin"].push_back(id); added++; }
    if (!added) return;
    write_file(p, py_dumps(j, PyDump{ 1 }) + "\n");
    log.push_back(strf("%s: %d added to its stock list", fs::path(col).filename().string().c_str(), added));
}

}  // namespace

// (folderdata 2026-11-26) the rule that a missing folder removes a man, from the record (ri_builtins.h)
std::vector<RecordedBuiltin> recorded_builtins(const json& ri, uint32_t sources) {
    std::vector<RecordedBuiltin> out;
    const json* rec = ri.is_object() && ri.contains("builtin_folders") && ri["builtin_folders"].is_object() ? &ri["builtin_folders"] : nullptr;
    if (!rec) return out;
    for (const Collection& c : collections()) {
        const uint32_t bit = bit_of(c.game);
        if (std::string(c.game) != "nomercy" && !(sources & bit)) continue;    // (his game isn't there now: he isn't in it)
        if (!rec->contains(c.game) || !(*rec)[c.game].is_object() || (*rec)[c.game].value("state", std::string()) != "done") continue;
        for (const char* id : c.ids) out.push_back({ id, c.folder });
    }
    return out;
}
const char* builtin_game_of(const std::string& sid) {
    for (const Collection& c : collections())
        for (const char* id : c.ids) if (sid == id) return c.game;
    return nullptr;
}
bool builtin_game_present(const std::string& game, uint32_t sources) { return game == "nomercy" || (sources & bit_of(game)) != 0; }

bool builtin_folders_pending(const json& ri, uint32_t sources) {
    const json* rec = ri.is_object() && ri.contains("builtin_folders") && ri["builtin_folders"].is_object() ? &ri["builtin_folders"] : nullptr;
    for (const Collection& c : collections()) {
        const uint32_t bit = bit_of(c.game);
        if (std::string(c.game) != "nomercy" && !(sources & bit)) continue;
        if (!rec || !rec->contains(c.game) || !(*rec)[c.game].is_object() || (*rec)[c.game].value("state", std::string()) != "done") return true;
    }
    return false;
}

BuiltinFoldersResult builtin_folders(const BuildPaths& P, Roms& R, json& ri, bool reimport, const std::function<void()>& save,
                                     std::vector<std::string>& log, std::vector<std::string>& report) {
    BuiltinFoldersResult res;
    if (!ri.contains("builtin_folders") || !ri["builtin_folders"].is_object()) ri["builtin_folders"] = json::object();
    json& rec = ri["builtin_folders"];
    // the frozen IDs and their game numbers (firstrun\romimport\roster_ids.json: the mod's gen\roster_ids.json)
    std::map<std::string, uint32_t> number_of_sid;
    {
        Bytes b;
        const json j = read_file_if(P.data / "roster_ids.json", b) ? json::parse(std::string(b.begin(), b.end()), nullptr, false) : json();
        if (j.is_object()) for (auto it = j.begin(); it != j.end(); ++it) if (it.value().is_number_integer()) number_of_sid[it.key()] = it.value().get<uint32_t>();
        if (number_of_sid.empty()) { log.push_back("built-in Superstars' folders: roster_ids.json can't be read -- none written"); return res; }
    }
    std::set<uint32_t> has;
    bool scanned = false;
    for (const Collection& c : collections()) {
        const bool nm = std::string(c.game) == "nomercy";
        if (!nm && !R.rom(c.game)) continue;                       // (a source game the player hasn't got: made when it comes)
        if (!reimport && rec.contains(c.game) && rec[c.game].is_object() && rec[c.game].value("state", std::string()) == "done") continue;
        if (!scanned) { has = who_has_a_folder(P.wrestlers, number_of_sid); scanned = true; }
        res.ran = true;
        rec[c.game] = { { "state", "failed" }, { "when", now_text() } };
        save();
        const fs::path col = P.wrestlers / fs::path(c.folder);
        json list = json::array();
        std::vector<std::string> listed;
        for (const char* id : c.ids) {
            const auto n = number_of_sid.find(id);
            if (n == number_of_sid.end()) { log.push_back(strf("built-in %s isn't in roster_ids.json: no folder", id)); continue; }
            if (has.count(n->second)) { res.had++; continue; }     // (he has a folder already, wherever it is: his, as it is)
            // his folder's name: his ID; a name taken (anything there, the player's or not) gets "_builtin", then "~2" ...
            fs::path dir = col / id;
            std::error_code ec;
            for (int k = 1; fs::exists(dir, ec); k++)
                dir = col / (k == 1 ? std::string(id) + "_builtin" : strf("%s_builtin~%d", id, k));
            if (dir.filename() != id) report.push_back(strf("%s\\%s is taken: the built-in %s's folder is %s", fs::path(c.folder).make_preferred().string().c_str(), id, id, dir.filename().string().c_str()));
            write_file(dir / "wrestler.json", wrestler_json(c, id));
            has.insert(n->second);
            listed.push_back(id);
            list.push_back(fs::relative(dir, P.wrestlers).generic_string());
            res.written++;
        }
        if (!listed.empty()) add_to_stock_list(col, listed, log, report);
        rec[c.game] = { { "state", "done" }, { "when", now_text() }, { "folders", list } };
        log.push_back(strf("%s: %zu built-in Superstars' folders written (wrestlers\\%s)", c.game, list.size(), fs::path(c.folder).make_preferred().string().c_str()));
        save();
    }
    return res;
}

}  // namespace ri

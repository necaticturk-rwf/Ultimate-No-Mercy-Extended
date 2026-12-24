// ri_wmmoves.cpp (phase3 p3folders / p3wmmoves, 2026-11-19): WrestleMania 2000's movesets and move library (ri_wmmoves.h).
//
// The Python this mirrors runs as one process per step: wmlib.py lib (the library and the rows) and wm2k_import.py (each
// man's moves.json and packed moveset), then wm2k_refresh.py over the folders. Every value that decides a byte is made here
// the same way, in the same order: the report lines port_wm_moveset writes and place_own / how_of read back are made as text
// and read back as the Python reads them (a line's "how" is what follows its last "(" -- even inside place_own's reasons),
// dicts keep their insertion order (OMap), max() keeps the first of equals, Counter.most_common the first inserted among
// equals (OrderedCounter), and the one Python set whose ORDER decides something (mkroster.stand_in's candidates, "cands[0]")
// is iterated in CPython 3.10's own order (PySet).
#include "ri_wmmoves.h"
#include "ri_data.h"
#include "ri_images.h"
#include "ri_json.h"
#include "ri_mips.h"
#include "ri_movelib.h"
#include "ri_saturdaynight.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <map>
#include <set>

namespace ri {

namespace {

// ---- Python's text, for the Latin-1 strings the move names are (wm2k.py decodes the games' names as latin-1) ----------
// (str.lower / isalnum / isdigit / split() on code points 0..255, as Python's Unicode tables have them)
bool py_space(uint8_t c) { return (c >= 9 && c <= 13) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0; }
bool py_digit(uint8_t c) { return (c >= '0' && c <= '9') || c == 0xB2 || c == 0xB3 || c == 0xB9; }
bool py_alpha(uint8_t c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == 0xAA || c == 0xB5 || c == 0xBA ||
           (c >= 0xC0 && c <= 0xD6) || (c >= 0xD8 && c <= 0xF6) || c >= 0xF8;
}
bool py_alnum(uint8_t c) { return py_alpha(c) || py_digit(c) || (c >= 0xBC && c <= 0xBE); }
std::string py_lower(const std::string& s) {
    std::string o = s;
    for (auto& ch : o) {
        uint8_t c = (uint8_t)ch;
        if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) ch = (char)(c + 0x20);
    }
    return o;
}
std::vector<std::string> py_split(const std::string& s) {
    std::vector<std::string> out; std::string w;
    for (char ch : s) {
        if (py_space((uint8_t)ch)) { if (!w.empty()) out.push_back(w); w.clear(); }
        else w += ch;
    }
    if (!w.empty()) out.push_back(w);
    return out;
}
bool py_isdigit(const std::string& w) {
    if (w.empty()) return false;
    for (char c : w) if (!py_digit((uint8_t)c)) return false;
    return true;
}
std::string latin1_to_utf8(const std::string& s) {
    std::string o;
    for (char ch : s) {
        uint8_t c = (uint8_t)ch;
        if (c < 0x80) o += (char)c;
        else { o += (char)(0xC0 | (c >> 6)); o += (char)(0x80 | (c & 0x3F)); }
    }
    return o;
}
std::string utf8_to_latin1(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        uint8_t c = (uint8_t)s[i];
        if (c < 0x80) o += (char)c;
        else if ((c & 0xE0) == 0xC0 && c <= 0xC3 && i + 1 < s.size()) { o += (char)(((c & 3) << 6) | ((uint8_t)s[i + 1] & 0x3F)); i++; }
        else fail("a move name past Latin-1");
    }
    return o;
}
// int(token): Python's int() of a decimal text (surrounding whitespace allowed)
long py_int(const std::string& t) {
    std::vector<std::string> w = py_split(t);
    if (w.size() != 1) fail("int(%s)", t.c_str());
    size_t n = 0; long v = std::stol(w[0], &n);
    if (n != w[0].size()) fail("int(%s)", t.c_str());
    return v;
}

// mkroster.py norm / stem
std::string norm(const std::string& s) {
    std::string o;
    for (char c : py_lower(s)) if (py_alnum((uint8_t)c)) o += c;
    return o;
}
std::string stem(const std::string& s) {
    std::string l = py_lower(s);
    for (auto& c : l) if (c == '/') c = ' ';
    std::string o;
    for (auto& w : py_split(l)) {
        if (py_isdigit(w) || py_isdigit(w.substr(0, w.size() - 1))) continue;
        if (!o.empty()) o += ' ';
        o += w;
    }
    return o;
}

// ---- a dict that keeps insertion order (an assignment to a key already there keeps its place) ----------------------
template <class V> struct OMap {
    std::vector<std::pair<int, V>> items;
    V* find(int k) { for (auto& it : items) if (it.first == k) return &it.second; return nullptr; }
    const V* find(int k) const { for (auto& it : items) if (it.first == k) return &it.second; return nullptr; }
    bool has(int k) const { return find(k) != nullptr; }
    V& set(int k, const V& v) { if (V* p = find(k)) { *p = v; return *p; } items.push_back({ k, v }); return items.back().second; }
    size_t size() const { return items.size(); }
};

// ---- CPython 3.10's set of ints, for its iteration order (Objects/setobject.c: set_add_entry, set_table_resize,
// set_insert_clean; LINEAR_PROBES 9, PERTURB_SHIFT 5, PySet_MINSIZE 8; an int's hash is itself) ---------------------
struct PySet {
    std::vector<long> t = std::vector<long>(8, -1);     // -1: an empty entry (the keys here are u16)
    size_t mask = 7, fill = 0, used = 0;
    static void insert_clean(std::vector<long>& tab, size_t mask, long key) {
        size_t perturb = (size_t)key, i = (size_t)key & mask;
        while (true) {
            if (tab[i] < 0) { tab[i] = key; return; }
            if (i + 9 <= mask)
                for (size_t j = 1; j <= 9; j++) if (tab[i + j] < 0) { tab[i + j] = key; return; }
            perturb >>= 5;
            i = (i * 5 + 1 + perturb) & mask;
        }
    }
    void resize(size_t minused) {
        size_t n = 8;
        while (n <= minused) n <<= 1;
        std::vector<long> nt(n, -1);
        for (long k : t) if (k >= 0) insert_clean(nt, n - 1, k);
        t.swap(nt); mask = n - 1; fill = used;
    }
    void add(long key) {
        size_t i = (size_t)key & mask, perturb = (size_t)key;
        size_t at;
        while (true) {
            if (t[i] < 0) { at = i; break; }
            if (t[i] == key) return;
            bool done = false;
            if (i + 9 <= mask)
                for (size_t j = 1; j <= 9; j++) {
                    if (t[i + j] < 0) { at = i + j; done = true; break; }
                    if (t[i + j] == key) return;
                }
            if (done) break;
            perturb >>= 5;
            i = (i * 5 + 1 + perturb) & mask;
        }
        t[at] = key; fill++; used++;
        if (fill * 5 < mask * 3) return;
        resize(used > 50000 ? used * 2 : used * 4);
    }
    std::vector<int> order() const { std::vector<int> o; for (long k : t) if (k >= 0) o.push_back((int)k); return o; }
    bool has(int k) const { for (long x : t) if (x == k) return true; return false; }
};

constexpr int NONE = INT_MIN;                // Python's None where an int is expected
constexpr int GOES_ON = 0x1E00;              // (a move record's flags: it goes on to its next step -- movex.c)
const int FRAME_AT[] = { 15, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
const int SOUND_AT[] = { 20, 22, 24, 26, 28, 30 };
constexpr uint32_t WM_ANIM0 = 0x1609, WM_ANIM_END = 0x2848, WM_ANIM_RECS = 0x435, WM_MOVE_RECS = 0x3AD, WM_REC_BYTES = 32;
constexpr uint32_t NM_ANIM0 = 0x2DD9, NM_ANIM_N = 0x169B, NM_ANIM_RECS = 0x2BF, NM_MOVE_RECS = 0x1EF;
constexpr uint32_t MOVE_SLOT_FLAGS = 0xE000;
// (V3) The lowest taunt_motion_similarity at which Saturday Night's and ECW's closest No Mercy taunt replaces the source
// taunt. Calibration (taunt_calibration, 2026-12-24): of the 37,865 pairs of different stock taunts that score above 0,
// 99.74 % score 75 or less, so a match at 75 is closer than nearly every unrelated pair
// (reports/universal-moveset-audit/MOVESET_MAPPING_METHODOLOGY.md).
constexpr int TAUNT_FLOOR = 75;
// (V3) How much closer by motion another stock move must be before it replaces the earlier carrier of a source animation.
constexpr int CARRIER_KEEP_MARGIN = 10;

// AKI animation streams contain a four-byte header followed by 49 halfwords
// per key. This comparison is deliberately useful for near twins only.
int near_pose_keys(const Bytes& source, const Bytes& target) {
    constexpr size_t key_size = 0x62, header_size = 4, samples = 9;
    if (source.size() <= header_size || target.size() <= header_size ||
        (source.size() - header_size) % key_size || (target.size() - header_size) % key_size)
        return 0;
    const auto source_end = be16(source, 0), target_end = be16(target, 0);
    if (source_end != target_end) return 0;
    const unsigned source_frames = be16(source, 2), target_frames = be16(target, 2);
    if (!source_frames || !target_frames ||
        5 * std::min(source_frames, target_frames) < 4 * std::max(source_frames, target_frames)) return 0;
    const size_t a = (source.size() - header_size) / key_size;
    const size_t b = (target.size() - header_size) / key_size;
    size_t equal = 0;
    for (size_t i = 0; i < samples; ++i) {
        const size_t x = header_size + (i * (a - 1) / (samples - 1)) * key_size;
        const size_t y = header_size + (i * (b - 1) / (samples - 1)) * key_size;
        for (size_t j = 0; j < key_size; ++j) equal += source[x + j] == target[y + j];
    }
    return int(100 * equal / (samples * key_size));
}

// How alike two taunt streams move (2026-12-22, Hulkamania taunt overhaul): 0 .. 100 from nine evenly spaced keys, each
// key's 49 halfwords compared as angles (the circular distance), with the end pose's kind required to agree (a taunt has
// to finish where the game expects him) and the frame counts within a factor of two. Unlike near_pose_keys (near twins
// only) it ranks different motions, so the closest No Mercy taunt can be picked when no identical one exists.
int taunt_motion_similarity(const Bytes& source, const Bytes& target) {
    constexpr size_t key_size = 0x62, header_size = 4, samples = 9, halfwords = key_size / 2;
    if (source.size() <= header_size || target.size() <= header_size ||
        (source.size() - header_size) % key_size || (target.size() - header_size) % key_size)
        return 0;
    if ((be16(source, 0) >> 10) != (be16(target, 0) >> 10)) return 0;
    const unsigned source_frames = be16(source, 2), target_frames = be16(target, 2);
    if (!source_frames || !target_frames || 2 * std::min(source_frames, target_frames) < std::max(source_frames, target_frames))
        return 0;
    const size_t a = (source.size() - header_size) / key_size;
    const size_t b = (target.size() - header_size) / key_size;
    double distance = 0;
    for (size_t i = 0; i < samples; ++i) {
        const size_t x = header_size + (i * (a - 1) / (samples - 1)) * key_size;
        const size_t y = header_size + (i * (b - 1) / (samples - 1)) * key_size;
        for (size_t j = 0; j < halfwords; ++j) {
            const unsigned d = uint16_t(be16(source, x + 2 * j) - be16(target, y + 2 * j));
            distance += std::min(d, 0x10000u - d) / 32768.0;
        }
    }
    const double frames = double(std::min(source_frames, target_frames)) / std::max(source_frames, target_frames);
    return int(100.0 * (1.0 - distance / (samples * halfwords)) * (0.75 + 0.25 * frames) + 0.5);
}

// (V3) The words of a move name that say which technique it is ("piledriver", "suplex", "sleeper"), without numbers,
// '@' marks and words that only say how or where it starts ("running", "counter", "drop", "attack").
std::set<std::string> technique_words(const std::string& name) {
    static const std::set<std::string> generic = { "running", "jumping", "diving", "flying", "counter", "double", "reverse",
        "big", "super", "quick", "front", "back", "side", "from", "to", "on", "the", "of", "with", "and", "attack", "hold",
        "move", "special", "top", "rope", "ropes", "corner", "ground", "drop", "r", "s", "a", "in", "over", "turnbuckle",
        "apron", "outside", "taunt", "generic", "none", "high", "low", "short", "long", "fake", "slow", "fast", "body" };
    std::set<std::string> words;
    std::string word;
    const auto flush = [&]() {
        if (word.size() > 1 && !generic.count(word)) words.insert(word);
        word.clear();
    };
    for (size_t i = 0; i < name.size(); ++i) {
        const unsigned char c = name[i];
        if (c == '@') { flush(); ++i; continue; }
        if (std::isalpha(c)) word += char(std::tolower(c));
        else flush();
    }
    flush();
    return words;
}

std::string technique_label(std::string name) {
    for (size_t at = name.find('@'); at != std::string::npos; at = name.find('@', at))
        name.erase(at, 2);
    return norm(stem(name));
}
// mkroster.py: WrestleMania 2000's grapples 86, 90, 94, 98 are No Mercy's 86, 88, 90, 92 (the rest of 86..101 not mapped)
const std::map<int, int> WM_SLOT = { { 86, 86 }, { 90, 88 }, { 94, 90 }, { 98, 92 } };
const std::map<int, int> WM_SLOT_INV = { { 86, 86 }, { 88, 90 }, { 90, 94 }, { 92, 98 } };
bool in_wm_block(int i) { return i >= 86 && i < 102; }
int wm_slot(int i0) { auto it = WM_SLOT.find(i0); return it == WM_SLOT.end() ? i0 : it->second; }
int wm_slot_inv(int i) { auto it = WM_SLOT_INV.find(i); return it == WM_SLOT_INV.end() ? i : it->second; }
const char* const NOT_SAME[] = { "name", "stand-in", "reference" };
bool not_same(const std::string& h) { for (auto* s : NOT_SAME) if (h == s) return true; return false; }
const char* const PORTED[] = { "jeff_jarrett", "the_blue_meanie" };
bool is_ported(const std::string& sid) { return sid == PORTED[0] || sid == PORTED[1]; }

using Slot = MoveSlot;

// No Mercy's unpacking / packing buffers (mkroster.py BUF_*) and functions
constexpr uint32_t BUF_M = 0x80780000, BUF_P = 0x80780100, BUF_S = 0x80781000, BUF_A = 0x80782000;
constexpr uint32_t VAN_UNPACK = 0x80005EFC, VAN_PACK = 0x80005EC0;

}  // namespace

MovesetUnpacked wm_unpack_moves(Emu& emu, const Bytes& moves, const Bytes& abilities, uint64_t max_steps) {
    emu.wbytes(BUF_M, moves);
    emu.wbytes(BUF_P, abilities);
    emu.wbytes(BUF_S, Bytes(0x800));
    emu.wbytes(BUF_A, Bytes(0x80));
    emu.call(0x80004D0C, { BUF_M, BUF_S, BUF_P, BUF_A }, {}, 0x807FF000, max_steps);
    MovesetUnpacked out;
    for (uint32_t i = 0; i < 292; i++) {
        const uint32_t p = BUF_S + 6 * i;
        out.first.push_back({ emu.r16(p), emu.r8(p + 2), emu.r8(p + 3), emu.r8(p + 4) });
    }
    for (uint32_t i = 0; i < 50; i++) out.second.push_back(sx16(emu.r16(BUF_A + 2 * i)));
    return out;
}

// ======================================================================================================================
struct WmMoveLib::Impl {
    Roms& R;
    const RomFiles *W = nullptr, *N = nullptr;
    const RomFiles* WH = nullptr;                       // (WrestleMania 2000's files: which animations wmanim's wm_h has)
    std::function<const Bytes&(uint32_t)> read_wm_file;  // a revision with its own file table
    bool bb_alone = false;                              // (arenasplit: Badd Blood's own in WrestleMania 2000's place: init_base)
    std::shared_ptr<const Bytes> wrom, nrom;
    std::vector<Who> who_;
    // the files' tables (wmanim.py WM1 / WM2 / NM1 / NM2: s16 each)
    std::vector<int> WM1, WM2, NM1, NM2;
    Bytes wrec, nrec;                                   // the move records (Moves: 0x3AD, 32 bytes; 0x1EF, 36 bytes)
    Bytes wanim_rec, nanim_rec;                         // the animations' records (Anims: 0x435 / 0x2BF, 36 bytes)
    std::map<int, std::string> WM_NAMES, NM_NAMES, vnames;     // latin-1
    std::map<std::string, int> by_hash;                 // (wmanim.py: md5 -> the lowest No Mercy animation file with it)
    std::map<int, int> nm_anim_cache;
    std::map<std::vector<int>, std::vector<int>> index; // (wmanim.py: No Mercy's ten values of a move -> its moves)
    // No Mercy's packing (mkroster.py LAYOUT, CAN)
    std::vector<std::pair<int, std::vector<int>>> LAYOUT;
    std::map<int, PySet> CAN;
    std::vector<std::vector<int>> VALS;                 // (mkroster.py VALS: each value list of the packing)
    std::map<int, std::vector<int>> CAN_kind;           // (sorted, 0 and 0xFFFF out: the "kind" range)
    // the RAM images: WrestleMania 2000's (wm2k.py RAM, a fresh copy a call) and No Mercy's at its Select (mkroster EV)
    Bytes wm2k_ram;
    std::unique_ptr<Emu> EV;
    std::vector<Bytes> van_sets;                        // (empty: van_sets[14] = None)
    std::map<int, std::pair<std::vector<Slot>, std::vector<int>>> van_cache;
    std::map<std::pair<int, int>, std::pair<std::vector<Slot>, std::vector<int>>> wm_unpack_cache;
    std::vector<WmRecord> roster, roster_img;
    // the derived entries (wmlib.py steps_of)
    std::map<int, std::vector<std::array<int, 3>>> nm_steps, wm_steps;
    std::set<int> nm_derived_entries;
    std::map<int, std::set<int>> taunt_slots;           // (fixes2.py win_pose: move -> the slots 224..235 it is in)
    bool taunts_made = false;

    // ---- Anims (wmlib.py): WrestleMania 2000's animation files as No Mercy plays them --------------------------------
    std::map<int, int> nm_of;                           // (WM2000 file -> No Mercy file, the very bytes)
    std::map<int, int> tail_of;                         // ((2026-11-20, revmoves2) WM2000 file -> No Mercy file, all bytes but the first)
    std::map<int, std::vector<int>> same_motion;        // ((ringfall) WM2000 file -> every such No Mercy file, lowest first)
    std::vector<std::map<int, int>> conv;
    std::map<int, int> snd, b0;
    std::map<std::pair<Bytes, Bytes>, int> content_ix; // (bytes, record) -> content number
    std::vector<std::pair<const Bytes*, Bytes>> contents;
    std::vector<std::unique_ptr<Bytes>> owned;
    std::map<int, int> get_cache;

    // ---- the library -----------------------------------------------------------------------------------------------
    struct LibMove {
        std::string id; int b, fa; bool has_cont; std::vector<int> cont; std::vector<int> key; bool sh0, sh1;
        std::vector<int> same_as; std::set<std::string> who; OrderedCounter<int> use;
        uint32_t pair_ix = 0, block_ix = 0; int base = 0;
    };
    std::vector<std::unique_ptr<LibMove>> lib;
    std::map<std::vector<int>, LibMove*> by_key;
    std::map<int, LibMove*> of_base;                    // (nullptr: None)
    std::vector<std::pair<int, std::string>> none;
    std::vector<int> bases;
    size_t n_steps_lib = 0;
    std::vector<std::pair<int, std::optional<std::map<int, int>>>> recmap;
    size_t rec_pairs = 0;

    struct HowT { int wmv, nmv; std::string how; };
    struct Mapped {
        std::vector<Slot> slots; std::vector<int> ab; std::map<int, HowT> how; std::map<int, Slot> placed_was;
        std::map<int, int> wm_at;
    };
    std::map<std::string, Mapped> maps;
    struct Id { std::string id; int wm, was, on; std::string how; };
    struct Var { int base, k, wv, nv, on; std::string why; LibMove* x = nullptr; };
    typedef std::vector<std::pair<int, int>> Rec;       // (record byte, value), in record_map's order
    struct SlotIds { OMap<Id> ids; OMap<std::string> kept, same; std::map<int, Rec> recs; };

    Impl(Roms& r) : R(r) {}

    // ---- small readers -------------------------------------------------------------------------------------------
    static std::vector<int> s16s(const Bytes& b) { std::vector<int> o; for (size_t i = 0; i + 1 < b.size(); i += 2) o.push_back(sx16(be16(b, i))); return o; }
    static int at(const std::vector<int>& v, long i) {      // v[i] as Python indexes a list (an IndexError: stop)
        if (i < 0) i += (long)v.size();
        if (i < 0 || i >= (long)v.size()) fail("wmmoves: list index %ld out of range", i);
        return v[(size_t)i];
    }
    const Bytes& wfile(uint32_t f) const {
        if (read_wm_file) return read_wm_file(f);
        static const Bytes empty;
        const Bytes* b = W->get(f);
        return b ? *b : empty;
    }

    // wm2k.py _names / _by_move: a game's move names by move number
    template<class Read>
    static std::map<int, std::string> names_of(const Read& read, std::initializer_list<uint32_t> files, uint32_t recfile) {
        std::vector<std::string> names;
        for (uint32_t f : files) {
            const Bytes& d = read(f);
            if (d.size() < 2 || be16(d, 0) > d.size()) fail("wmmoves: invalid name table in file 0x%X", f);
            int n = be16(d, 0) / 2;
            for (int i = 0; i < n; i++) {
                uint32_t o = be16(d, 2 * i);
                if (o >= d.size()) fail("wmmoves: invalid name offset in file 0x%X", f);
                auto z = std::find(d.begin() + o, d.end(), 0);
                if (z == d.end()) fail("wmmoves: a name without its end");
                names.push_back(std::string(d.begin() + o, z));
            }
        }
        const Bytes& d = read(recfile);
        std::map<int, std::string> out;
        for (size_t i = 0; i < d.size() / 20; i++) {
            size_t k = be16(d, 20 * i);
            if (k < names.size() && !names[k].empty()) out[10 * (int)i] = names[k];
        }
        return out;
    }
    static std::string get_name(const std::map<int, std::string>& m, int k, const std::string& dflt = "") {
        auto it = m.find(k); return it == m.end() ? dflt : it->second;
    }

    // ---- wmanim.py nm_anim / nm_move -----------------------------------------------------------------------------------
    int nm_anim(int v) {
        if (v <= 0) return v;
        auto c = nm_anim_cache.find(v);
        if (c != nm_anim_cache.end()) return c->second;
        // (wmanim.wm_h: a file WrestleMania 2000 has (hashes.pkl), hashed as the run's files have it -- use_rom_files /
        //  baddblood\game.py moveset put the game's own bytes in for the animations 0x1609..0x2847; the rest stay
        //  WrestleMania 2000's)
        int r = NONE;
        uint32_t f = (uint32_t)(v + 0x19DB);
        const Bytes* b = read_wm_file ? &wfile(f) : WH->get(f);
        if (b) {
            if (!read_wm_file && W != WH && f >= WM_ANIM0 && f < WM_ANIM_END) b = &wfile(f);
            auto it = by_hash.find(md5_hex(*b)); if (it != by_hash.end()) r = it->second - 0x3322;
        }
        nm_anim_cache[v] = r;
        return r;
    }
    template<class Translate>
    std::vector<int> animation_matches(int m, const Translate& translate) {
        int base = m - m % 10;
        std::vector<int> t;
        bool any = false;
        for (int i = base; i < base + 10 && i < (int)WM1.size(); i++) {
            int x = translate(WM1[i]);
            if (x == NONE) return {};
            any |= x > 0;
            t.push_back(x);
        }
        if (!any) return {};
        auto it = index.find(t);
        std::vector<int> o;
        if (it != index.end()) for (int x : it->second) o.push_back(x + m % 10);
        return o;
    }
    std::vector<int> nm_move(int m) {
        return animation_matches(m, [&](int animation) { return nm_anim(animation); });
    }

    // ---- the MIPS runs: WrestleMania 2000's unpacking (wm2k.py unpack_moves), No Mercy's (mkroster.py unpack / pack) ---
    const std::pair<std::vector<Slot>, std::vector<int>>& wm_unpack(int mv_file, int ab_file) {
        auto key = std::make_pair(mv_file, ab_file);
        auto it = wm_unpack_cache.find(key);
        if (it != wm_unpack_cache.end()) return it->second;
        Emu E(wm2k_ram);                                   // (a fresh copy of the image a call, as wm2k.py's Emu(RAM))
        return wm_unpack_cache.emplace(key, wm_unpack_moves(E, wfile(mv_file), wfile(ab_file))).first->second;
    }
    std::pair<std::vector<Slot>, std::vector<int>> nm_unpack(const uint8_t* moves, const uint8_t* params) {
        Emu& E = *EV;
        E.wbytes(BUF_M, moves, 0xB8); E.wbytes(BUF_P, params, 0x20);
        E.wbytes(BUF_S, Bytes(0x800)); E.wbytes(BUF_A, Bytes(0x80));
        E.call(VAN_UNPACK, { BUF_M, BUF_S, BUF_P, BUF_A });
        std::vector<Slot> s; std::vector<int> a;
        for (int i = 0; i < 292; i++) { uint32_t p = BUF_S + 6 * i; s.push_back({ E.r16(p), E.r8(p + 2), E.r8(p + 3), E.r8(p + 4) }); }
        for (int i = 0; i < 55; i++) a.push_back(sx16(E.r16(BUF_A + 2 * i)));
        return { s, a };
    }
    Bytes nm_pack(const std::vector<Slot>& slots, const std::vector<int>& ab) {
        Emu& E = *EV;
        E.wbytes(BUF_S, Bytes(0x800)); E.wbytes(BUF_A, Bytes(0x80)); E.wbytes(BUF_M, Bytes(0xB8)); E.wbytes(BUF_P, Bytes(0x20));
        for (size_t i = 0; i < slots.size(); i++) {
            E.w16(BUF_S + 6 * (uint32_t)i, slots[i].m); E.w8(BUF_S + 6 * (uint32_t)i + 2, slots[i].f2);
            E.w8(BUF_S + 6 * (uint32_t)i + 3, slots[i].f3); E.w8(BUF_S + 6 * (uint32_t)i + 4, slots[i].f4);
        }
        for (size_t i = 0; i < ab.size(); i++) E.w16(BUF_A + 2 * (uint32_t)i, ab[i] & 0xFFFF);
        E.call(VAN_PACK, { BUF_S, BUF_M, BUF_A, BUF_P });
        Bytes o = E.rbytes(BUF_M, 0xB8), p = E.rbytes(BUF_P, 0x20);
        o.insert(o.end(), p.begin(), p.end());
        return o;
    }
    const std::pair<std::vector<Slot>, std::vector<int>>& van_unpacked(int o) {
        auto it = van_cache.find(o);
        if (it != van_cache.end()) return it->second;
        if (o < 0 || o >= (int)van_sets.size() || van_sets[o].empty()) fail("wmmoves: No Mercy has no moveset at ordinal %d", o);
        return van_cache[o] = nm_unpack(van_sets[o].data(), van_sets[o].data() + 0xB8);
    }

    // ---- mkroster.py fits / stand_in ---------------------------------------------------------------------------------
    bool in_can(int i, int v) const { auto it = CAN.find(i); return it != CAN.end() && it->second.has(v); }
    bool fits(int i, int v) const {
        auto it = CAN.find(i);
        if (it == CAN.end()) return false;
        if (it->second.has(v)) return true;
        auto& k = CAN_kind.at(i);
        return !k.empty() && k.front() <= v && v <= k.back();
    }
    size_t n_can_moves(int i) const { auto it = CAN_kind.find(i); return it == CAN_kind.end() ? 0 : it->second.size(); }
    int stand_in(int slot, const std::string& nmname, int ref) {
        if (nmname.empty() || nmname == "None" || !CAN.count(slot)) return ref;
        std::string st = stem(nmname);
        std::vector<int> order = CAN.at(slot).order();      // (the set's own iteration order: cands[0] depends on it)
        std::vector<int> cands;
        for (int m : order) if (m != 0 && m != 0xFFFF && stem(get_name(vnames, m)) == st) cands.push_back(m);
        if (cands.empty()) {
            std::vector<std::string> wv = py_split(st);
            std::set<std::string> words(wv.begin(), wv.end());
            std::vector<std::pair<int, int>> scored;
            for (int m : order) {
                if (m == 0 || m == 0xFFFF) continue;
                std::vector<std::string> mw = py_split(stem(get_name(vnames, m)));
                std::set<std::string> ms(mw.begin(), mw.end());
                int n = 0; for (auto& w : words) n += (int)ms.count(w);
                scored.push_back({ n, m });
            }
            std::pair<int, int> best = { 0, 0 };
            if (!scored.empty()) best = *std::max_element(scored.begin(), scored.end());
            if (best.first >= std::max(1, (int)words.size() - 1) && best.first >= 1)
                for (auto& [sc, m] : scored) if (sc == best.first) cands.push_back(m);
        }
        if (cands.empty()) return ref;
        return std::find(cands.begin(), cands.end(), ref) != cands.end() ? ref : cands[0];
    }

    // ---- mkroster.py port_wm_moveset (report lines as the Python writes them) -----------------------------------------
    std::string nm_name_of(int v) { int b = v - v % 10; return get_name(vnames, b, get_name(NM_NAMES, b)); }
    void port_wm_moveset(const std::string& key, int mv_file, int ab_file, int ref_ord, std::vector<std::string>& report,
                         std::vector<Slot>& out, std::vector<int>& ab) {
        auto& [wslots, wab] = wm_unpack(mv_file, ab_file);
        auto& [rslots, rab] = van_unpacked(ref_ord);
        // (names -> No Mercy's moves, first No Mercy's names files' then names.pkl's, each by move number)
        std::map<std::string, std::vector<int>> ix;
        for (auto* src : { &NM_NAMES, &vnames })
            for (auto& [k, v] : *src) {
                if (k % 10) continue;
                auto& l = ix[norm(v)];
                if (std::find(l.begin(), l.end(), k) == l.end()) l.push_back(k);
            }
        out = rslots;
        for (int i0 = 0; i0 < (int)wslots.size(); i0++) {
            int m = wslots[i0].m, f2 = wslots[i0].f2, f3 = wslots[i0].f3, f4 = wslots[i0].f4;
            if (in_wm_block(i0) && !WM_SLOT.count(i0)) continue;
            int i = wm_slot(i0);
            std::string name = (m != 0 && m != 0xFFFF) ? get_name(WM_NAMES, m - m % 10) : "";
            int v; std::string how;
            if (m == 0 || m == 0xFFFF) { v = m; how = "none"; }
            else {
                v = NONE;
                std::vector<int> c;
                for (int x : nm_move(m)) if (fits(i, x)) c.push_back(x);
                if (!c.empty()) {
                    v = c[0];
                    for (int x : c) if (in_can(i, x)) { v = x; break; }
                    how = "animation";
                }
                if (v == NONE) {
                    std::string n0 = norm(name);
                    for (const std::string& k : { n0, n0 + "01" }) {
                        c.clear();
                        auto it = ix.find(k);
                        if (it != ix.end()) for (int x : it->second) if (fits(i, x + m % 10)) c.push_back(x + m % 10);
                        if (!c.empty()) {
                            v = c[0];
                            for (int x : c) if (in_can(i, x)) { v = x; break; }
                            how = "name"; break;
                        }
                    }
                }
                if (v == NONE) {
                    v = CAN.count(i) ? stand_in(i, name, rslots[i].m) : rslots[i].m;
                    how = v != rslots[i].m ? "stand-in" : "reference";
                    if (how == "reference") { f2 = rslots[i].f2; f3 = rslots[i].f3; f4 = rslots[i].f4; }
                }
            }
            if (how != "animation")
                report.push_back(strf("  %s slot %3d: WM2000 %5d %-34s -> %5d %-28s (%s)", key.c_str(), i, m, name.c_str(), v,
                                      nm_name_of(v).c_str(), how.c_str()));
            if (v == 0xFFFF && CAN.count(i) && !CAN.at(i).has(0xFFFF)) v = 0;
            out[i] = { v, f2, f3, f4 };
        }
        ab = rab;
        for (int j = 0; j < 31; j++) ab[j] = wab[j];
        ab[18] = 3; ab[19] = 0;
        for (int j = 31; j < 39; j++) ab[j] = 0;
        static const int AMAP[][2] = { { 39, 35 }, { 40, 36 }, { 42, 37 }, { 43, 38 }, { 44, 39 }, { 45, 40 }, { 46, 41 },
                                       { 47, 42 }, { 49, 44 }, { 50, 45 }, { 51, 46 }, { 52, 47 }, { 53, 48 }, { 54, 49 } };
        for (auto& p : AMAP) ab[p[0]] = wab[p[1]];
        ab[41] = 0; ab[48] = 0;
        for (int j = 0; j < 3; j++) ab[j] = rab[j];
    }

    // ---- the move records (wmlib.py Moves; game.py place_own's wr / nr) ------------------------------------------------
    const uint8_t* wm_rec(int m) const {         // None: nullptr
        int r = (m >= 0 && m < (int)WM2.size()) ? WM2[m] : 0;
        if (r <= 0) return nullptr;
        if ((size_t)WM_REC_BYTES * r + WM_REC_BYTES > wrec.size()) fail("wmmoves: WM2000 move record %d past its file", r);
        return &wrec[WM_REC_BYTES * r];
    }
    const uint8_t* nm_rec(int m) const {
        int r = (m >= 0 && m < (int)NM2.size()) ? NM2[m] : 0;
        if (r <= 0) return nullptr;
        if ((size_t)36 * r + 36 > nrec.size()) fail("wmmoves: No Mercy move record %d past its file", r);
        return &nrec[36 * r];
    }
    uint32_t wm_flags(int m) const {               // (Moves.wm_flags: WM2[m] unchecked, as the Python)
        int r = at(WM2, m);
        if (r <= 0) return 0;
        if ((size_t)WM_REC_BYTES * r + 0x20 > wrec.size()) fail("wmmoves: WM2000 move record %d past its file", r);
        return be32(wrec, WM_REC_BYTES * r + 0x1C);
    }
    uint32_t nm_flags(int m) const { const uint8_t* p = nm_rec(m); return p ? be32(p + 0x20) : 0; }
    std::pair<bool, bool> wm_shape(int b) const {
        bool g0 = wm_flags(b) & GOES_ON;
        bool g1 = at(WM1, b + 1) > 0 && (wm_flags(b) & GOES_ON) && (wm_flags(b + 1) & GOES_ON);
        return { g0, g1 };
    }
    std::pair<bool, bool> nm_shape(int m) const {
        bool g0 = nm_flags(m) & GOES_ON;
        return { g0, g0 && (nm_flags(m + 1) & GOES_ON) };
    }

    // ---- game.py place_own: the slot rule (the very move in its slot, where the game allows it) ------------------------
    void place_own(const std::string& key, int mv_file, int ab_file, std::vector<Slot>& out, std::vector<std::string>& report,
                   std::map<int, Slot>& placed_was) {
        placed_was.clear();
        auto& ws = wm_unpack(mv_file, ab_file).first;
        std::map<int, std::array<int, 3>> flags_at;
        for (int i0 = 0; i0 < (int)ws.size(); i0++) {
            if (in_wm_block(i0) && !WM_SLOT.count(i0)) continue;
            flags_at[wm_slot(i0)] = { ws[i0].f2, ws[i0].f3, ws[i0].f4 };
        }
        auto goes = [](const uint8_t* rec, int a) { return rec && (be32(rec + a) & GOES_ON); };
        auto shape_wm = [&](int m) { bool g = goes(wm_rec(m), 0x1C); return std::make_pair(g, g && goes(wm_rec(m + 1), 0x1C)); };
        auto shape_nm = [&](int m) { bool g = goes(nm_rec(m), 0x20); return std::make_pair(g, g && goes(nm_rec(m + 1), 0x20)); };
        std::string head = "  " + key + " slot ";
        for (auto& l : report) {
            if (l.rfind(head, 0) != 0 || l.find("WM2000") == std::string::npos) continue;
            std::string how = l.substr(l.rfind('(') + 1);
            while (!how.empty() && (how.back() == ')' || how.back() == ' ' || how.back() == '\n')) how.pop_back();
            if (!not_same(how)) continue;
            int i = (int)py_int(l.substr(l.find(" slot ") + 6, l.find(':', l.find(" slot ") + 6) - (l.find(" slot ") + 6)));
            int m = (int)py_int(py_split(l.substr(l.find("WM2000") + 6))[0]);
            std::vector<int> c = nm_move(m);
            if (c.empty()) continue;
            size_t lists = n_can_moves(i);
            std::set<std::string> why;                  // (sorted(set(why)) on joining)
            if (lists <= 1) why.insert("the slot holds one move for everyone in No Mercy");
            std::vector<int> ok;
            for (int x : c) {
                if (!nm_rec(x) || !wm_rec(m)) { why.insert(strf("%d has no record", x)); continue; }
                if (nm_rec(x)[3] != wm_rec(m)[3]) {
                    why.insert(strf("No Mercy's %d is another kind of move (record byte 3: %d, WrestleMania 2000's %d)", x, nm_rec(x)[3], wm_rec(m)[3]));
                    continue;
                }
                if (shape_nm(x) != shape_wm(m)) { why.insert(strf("No Mercy's %d goes on otherwise", x)); continue; }
                ok.push_back(x);
            }
            if (lists <= 1 || ok.empty()) {
                std::string r = l;
                while (!r.empty() && py_space((uint8_t)r.back())) r.pop_back();
                r += " -- not placed: ";
                bool first = true;
                for (auto& w : why) { if (!first) r += "; "; first = false; r += w; }
                l = r;
                continue;
            }
            int x = ok[0];
            if (!placed_was.count(i)) placed_was[i] = out[i];
            auto fa = flags_at.find(i);
            out[i] = fa != flags_at.end() ? Slot{ x, fa->second[0], fa->second[1], fa->second[2] } : Slot{ x, out[i].f2, out[i].f3, out[i].f4 };
            int was = (int)py_int(py_split(l.substr(l.find("->") + 2))[0]);
            l = strf("  %s slot %3d: WM2000 %5d %-34s -> %5d %-28s (animation, placed: No Mercy's lists hold it in other slots only; was %d by %s)",
                     key.c_str(), i, m, get_name(WM_NAMES, m - m % 10).c_str(), x, nm_name_of(x).c_str(), was, how.c_str());
        }
    }

    // wmlib.py how_of: the report lines -> {slot: (WM2000 move, No Mercy move, how)}
    static std::map<int, HowT> how_of(const std::vector<std::string>& rep) {
        std::map<int, HowT> how;
        for (auto& l : rep) {
            if (l.find(" slot ") == std::string::npos || l.find("WM2000") == std::string::npos) continue;
            size_t s = l.find(" slot ") + 6;
            int i = (int)py_int(l.substr(s, l.find(':', s) == std::string::npos ? std::string::npos : l.find(':', s) - s));
            int wmv = (int)py_int(py_split(l.substr(l.find("WM2000") + 6))[0]);
            int nmv = (int)py_int(py_split(l.substr(l.find("->") + 2))[0]);
            size_t p = l.rfind('(');
            if (p == std::string::npos) fail("wmmoves: a report line without its how");
            std::string h = l.substr(p + 1);
            while (!h.empty() && (h.back() == ')' || h.back() == ' ' || h.back() == '\n')) h.pop_back();
            how[i] = { wmv, nmv, h };
        }
        return how;
    }

    // game.py moveset_of + wmlib.py mapped / wm_moves: a man's slots as the handler maps them
    Mapped& mapped(const std::string& sid, int mv_file, int ab_file, int ref_ord) {
        auto it = maps.find(sid);
        if (it != maps.end()) return it->second;
        Mapped M;
        std::vector<std::string> rep;
        port_wm_moveset(sid, mv_file, ab_file, ref_ord, rep, M.slots, M.ab);
        place_own(sid, mv_file, ab_file, M.slots, rep, M.placed_was);
        M.how = how_of(rep);
        auto& ws = wm_unpack(mv_file, ab_file).first;
        for (int i0 = 0; i0 < (int)ws.size(); i0++) {
            if (in_wm_block(i0) && !WM_SLOT.count(i0)) continue;
            M.wm_at[wm_slot(i0)] = ws[i0].m;
        }
        return maps[sid] = M;
    }

    // ---- Anims ---------------------------------------------------------------------------------------------------------
    bool ok(int f) const { return f >= (int)WM_ANIM0 && f < (int)WM_ANIM_END && wfile(f).size() > 8; }
    const uint8_t* wa_rec(int f) const {
        size_t o = 36 * (size_t)(f - WM_ANIM0);
        if (o + 36 > wanim_rec.size()) fail("wmmoves: WM2000 animation record of 0x%X past its file", f);
        return &wanim_rec[o];
    }
    const uint8_t* na_rec(int g) const {
        size_t o = 36 * (size_t)(g - NM_ANIM0);
        if (o + 36 > nanim_rec.size()) fail("wmmoves: No Mercy animation record of 0x%X past its file", g);
        return &nanim_rec[o];
    }
    void anims_init() {
        nanim_rec = (*N)(NM_ANIM_RECS); wanim_rec = wfile(WM_ANIM_RECS);
        std::map<std::string, int> nm_by;
        for (uint32_t g = NM_ANIM0; g < NM_ANIM0 + NM_ANIM_N; g++) {
            const Bytes* b = N->get(g);
            if (b) nm_by.emplace(md5_hex(*b), (int)g);
        }
        for (uint32_t f = WM_ANIM0; f < WM_ANIM_END; f++) {
            const Bytes& b = wfile(f);
            if (b.size() > 8) { auto it = nm_by.find(md5_hex(b)); if (it != nm_by.end()) nm_of[(int)f] = it->second; }
        }
        // (2026-11-20, revmoves2) a file No Mercy has but for the first byte (the header's end pose and turn): No Mercy's bytes
        // and record, the lowest-numbered such file (wmlib.py tail_of); the rules below are learned from nm_of, as before
        {
            std::map<Bytes, int> nm_tail;
            for (uint32_t g = NM_ANIM0; g < NM_ANIM0 + NM_ANIM_N; g++) {
                const Bytes* b = N->get(g);
                if (b && b->size() > 8) nm_tail.emplace(Bytes(b->begin() + 1, b->end()), (int)g);
            }
            for (uint32_t f = WM_ANIM0; f < WM_ANIM_END; f++) {
                const Bytes& b = wfile(f);
                if (b.size() <= 8 || nm_of.count((int)f)) continue;
                auto it = nm_tail.find(Bytes(b.begin() + 1, b.end()));
                if (it != nm_tail.end()) tail_of[(int)f] = it->second;
            }
        }
        // (ringfall, 2026-11-28) every No Mercy file of such a twin's motion, lowest first: No Mercy plays one motion in several
        // files, each with a record of its own for its use, and get() takes the one whose record ends where WrestleMania
        // 2000's own does (wmlib.py the same)
        {
            std::map<std::string, std::vector<int>> all_by;
            std::map<Bytes, std::vector<int>> all_tail;
            for (uint32_t g = NM_ANIM0; g < NM_ANIM0 + NM_ANIM_N; g++) {
                const Bytes* b = N->get(g);
                if (!b) continue;
                all_by[md5_hex(*b)].push_back((int)g);
                if (b->size() > 8) all_tail[Bytes(b->begin() + 1, b->end())].push_back((int)g);
            }
            for (auto& [f, g] : nm_of) same_motion[f] = all_by[md5_hex(wfile((uint32_t)f))];
            for (auto& [f, g] : tail_of) { const Bytes& b = wfile((uint32_t)f); same_motion[f] = all_tail[Bytes(b.begin() + 1, b.end())]; }
        }
        // learn: per record byte the most usual No Mercy value, the sounds' numbers, an animation's first byte
        std::vector<std::map<int, OrderedCounter<int>>> m(36);
        std::vector<int> m_order;                       // (unused: dict order doesn't matter for a lookup table)
        std::map<int, OrderedCounter<int>> sm, bz;
        for (auto& [f, g] : nm_of) {
            const uint8_t* wr = wa_rec(f); const uint8_t* nr = na_rec(g);
            for (int k = 0; k < 36; k++) m[k][wr[k]].add(nr[k]);
            for (int a : SOUND_AT) if (nr[a] && nr[a] == wr[a]) sm[wr[a + 1]].add(nr[a + 1]);
            bz[wfile(f)[0]].add((*N)(g)[0]);
        }
        conv.resize(36);
        for (int k = 0; k < 36; k++) for (auto& [v, c] : m[k]) conv[k][v] = c.most();
        for (auto& [v, c] : sm) snd[v] = c.most();
        for (auto& [v, c] : bz) b0[v] = c.most();
    }
    int intern(const Bytes* data, Bytes rec) {
        auto key = std::make_pair(*data, rec);
        auto it = content_ix.find(key);
        if (it != content_ix.end()) return it->second;
        int n = (int)contents.size();
        content_ix.emplace(std::move(key), n);
        contents.push_back({ data, std::move(rec) });
        return n;
    }
    int get(int f) {                                    // (Anims.get: the content's number)
        auto c = get_cache.find(f);
        if (c != get_cache.end()) return c->second;
        int r;
        int twin = -1;                                  // (No Mercy's file: the same bytes, or (revmoves2) all but the first)
        if (auto it = nm_of.find(f); it != nm_of.end()) twin = it->second;
        else if (auto t2 = tail_of.find(f); t2 != tail_of.end()) twin = t2->second;
        // (ringfall, 2026-11-28) of the No Mercy files with that motion, the lowest whose record ends where WrestleMania 2000's
        // own does (byte 0's low half, the end level), else the lowest: the end level is the use's. wm2000:4360's man (49
        // WrestleMania 2000 imports, most at entry 17 on No Mercy's 16584) was 0x3317 -- the lowest of four, whose record ends at 7,
        // the climb into the ring's (place bit 0x20, the ring's bit cleared): the man lay in the ring as if half way in, and
        // ended up under the ring (a player's report on 0.86.0, the same file through Revenge's 126e_1272: ri_movelib.cpp xref).
        // Of the library's moves it changes that one and two more, which now end on the mat (1, WrestleMania 2000's own):
        // wm2000:3608's man (played on No Mercy's 3988, whose own files 0x3CF6 / 0x3CF7 end there too) and wm2000:4240 (no
        // moveset plays it); the move IDs, the movesets and the rules learned from the twins come out the same
        if (twin >= 0 && (na_rec(twin)[0] & 15) != (wa_rec(f)[0] & 15)) {
            auto sm = same_motion.find(f);
            if (sm != same_motion.end())
                for (int g : sm->second) if ((na_rec(g)[0] & 15) == (wa_rec(f)[0] & 15)) { twin = g; break; }
        }
        if (twin >= 0) {
            const uint8_t* nr = na_rec(twin);
            r = intern(&(*N)(twin), Bytes(nr, nr + 36));
        } else {
            auto d = std::make_unique<Bytes>(wfile(f));
            auto b = b0.find((*d)[0]); if (b != b0.end()) (*d)[0] = (uint8_t)b->second;
            const uint8_t* wr = wa_rec(f);
            Bytes rec(36);
            for (int k = 0; k < 36; k++) { auto cv = conv[k].find(wr[k]); rec[k] = (uint8_t)(cv == conv[k].end() ? wr[k] : cv->second); }
            for (int k : FRAME_AT) rec[k] = wr[k];
            for (int a : SOUND_AT) { auto s = snd.find(wr[a + 1]); rec[a + 1] = (uint8_t)(s == snd.end() ? wr[a + 1] : s->second); }
            owned.push_back(std::move(d));
            r = intern(owned.back().get(), std::move(rec));
        }
        return get_cache[f] = r;
    }

    // ---- wmlib.py derived_table / steps_of ---------------------------------------------------------------------------
    static std::vector<std::array<int, 3>> derived_table(std::span<const uint8_t> rom) {
        Bytes start;
        for (int e : { 5, 10, 15 }) { int v[3] = { e, -4, 2 }; for (int x : v) { start.push_back((uint8_t)((x >> 8) & 0xFF)); start.push_back((uint8_t)(x & 0xFF)); } }
        auto it = std::search(rom.begin(), rom.end(), start.begin(), start.end());
        if (it == rom.end()) fail("wmlib: the derived entries' table isn't in this ROM");
        size_t a = it - rom.begin();
        std::vector<std::array<int, 3>> out;
        while (true) {
            if (a + 6 > rom.size() || out.size() >= 292) fail("wmlib: invalid derived entries table");
            int e = sx16(be16(rom.data() + a)), to = sx16(be16(rom.data() + a + 2)), step = sx16(be16(rom.data() + a + 4));
            if (e == -1) return out;
            out.push_back({ e, to <= 0 ? std::max(1, -to) : -to, step }); a += 6;
        }
    }
    static std::map<int, std::vector<std::array<int, 3>>> steps_of(const std::vector<std::array<int, 3>>& table) {
        std::map<int, std::vector<std::array<int, 3>>> out;
        for (auto& [e, n, step] : table)
            if (n > 0) { std::vector<std::array<int, 3>> v; for (int k = 1; k <= n; k++) v.push_back({ e + k, k, step }); out[e] = v; }
        return out;
    }

    // ---- the library -----------------------------------------------------------------------------------------------
    std::string none_of(int b, const std::string& dflt) const {
        std::string r = dflt; bool f = false;
        for (auto& [x, w] : none) if (x == b) { r = w; f = true; }
        (void)f; return r;
    }
    LibMove* lib_move(int b) {
        auto it = of_base.find(b);
        if (it != of_base.end()) return it->second;
        int v0 = at(WM1, b), fa = v0 + 0x19DB;
        if (v0 <= 0 || !(ok(fa) && ok(fa + 1))) {
            none.push_back({ b, strf("its first step has no animation pair (value %d)", v0) }); of_base[b] = nullptr; return nullptr;
        }
        auto [go0, go1] = wm_shape(b);
        bool has_cont = false; std::vector<int> cont;
        if (go0 && at(WM1, b + 1) > 0) {
            int f1 = WM1[b + 1] + 0x19DB;
            bool all = true; for (int k = 0; k < 8; k++) all = all && ok(f1 + k);
            if (all) { has_cont = true; for (int k = 0; k < 8; k++) cont.push_back(f1 + k); }
            else none.push_back({ b, "its next step's files aren't all there: played without them" });
        }
        std::vector<int> key = { get(fa), get(fa + 1) };
        for (int c : cont) key.push_back(get(c));
        auto k = by_key.find(key);
        if (k != by_key.end()) { k->second->same_as.push_back(b); of_base[b] = k->second; return k->second; }
        auto x = std::make_unique<LibMove>();
        x->id = strf("wm2000:%d", b); x->b = b; x->fa = fa; x->has_cont = has_cont; x->cont = cont; x->key = key;
        x->sh0 = go0; x->sh1 = go1;
        LibMove* p = x.get();
        lib.push_back(std::move(x)); by_key[key] = p; of_base[b] = p;
        return p;
    }
    std::pair<bool, bool> want_of(const LibMove* x) const { return x->has_cont ? std::make_pair(x->sh0, x->sh1) : std::make_pair(false, false); }

    int same_steps(int b, int v) {
        int n = 0;
        int vb = v - v % 10;
        for (int k = 0; k < 10; k++) {
            if (b + k >= (int)WM1.size() || vb + k >= (int)NM1.size() || vb + k < 0) break;
            int x = nm_anim(WM1[b + k]), y = NM1[vb + k];
            if (x != NONE && x == y && x) n++;
        }
        return n;
    }
    bool nm_plays(const LibMove* x, int v) {
        int f = (v >= 0 && v < (int)NM1.size() && NM1[v]) ? NM1[v] + 0x3322 : NONE;
        auto of = [&](int c) { auto it = nm_of.find(c); return it == nm_of.end() ? NONE : it->second; };
        if (f == NONE || of(x->fa) != f || of(x->fa + 1) != f + 1) return false;
        if (!x->has_cont) return true;
        int g = at(NM1, v + 1) ? NM1[v + 1] + 0x3322 : NONE;
        if (g == NONE) return false;
        for (size_t k = 0; k < x->cont.size(); k++) if (of(x->cont[k]) != g + (int)k) return false;
        return true;
    }

    // wmlib.py base_ids
    void base_ids(const std::string& sid, const std::map<int, HowT>& how, bool count, SlotIds& S) {
        if (is_ported(sid)) return;
        for (auto& [i, H] : how) {
            if (!not_same(H.how)) continue;
            int wmv = H.wmv, v = H.nmv, b = wmv - wmv % 10;
            auto ob = of_base.find(b);
            if (ob == of_base.end() || !ob->second) {
                S.kept.set(i, strf("WrestleMania 2000's %d: %s", wmv, none_of(b, "no library move").c_str())); continue;
            }
            if (wmv % 10) { S.kept.set(i, strf("WrestleMania 2000's %d is a later step of a move: no library move", wmv)); continue; }
            LibMove* x = ob->second;
            if (v == 0 || v == 0xFFFF) { S.kept.set(i, strf("the slot holds no move in No Mercy (his reference's is %d)", v)); continue; }
            if (n_can_moves(i) == 1) {
                S.kept.set(i, strf("the slot holds one move for everyone in No Mercy (%d): an engine move, kept", v)); continue;
            }
            int on = v; std::string why = H.how;
            auto want = want_of(x);
            if (nm_shape(v) != want) {
                std::vector<int> c;
                for (int m = 0; m < (int)NM1.size() - 9; m += 10)
                    if (fits(i, m) && NM1[m] > 0 && nm_shape(m) == want) c.push_back(m);
                if (c.empty()) { S.kept.set(i, strf("no No Mercy move of the slot's kind goes on as WrestleMania 2000's %d does", wmv)); continue; }
                // max(c, key=(same_steps(b, m), m in CAN[i], -abs(m - v))): the first of the greatest
                auto keyf = [&](int m) { return std::make_tuple(same_steps(b, m), (int)in_can(i, m), -std::abs(m - v)); };
                on = c[0]; auto best = keyf(on);
                for (size_t j = 1; j < c.size(); j++) { auto kk = keyf(c[j]); if (kk > best) { best = kk; on = c[j]; } }
                why = strf("%s; on %d (the slot's %d goes on otherwise)", H.how.c_str(), on, v);
            }
            if (on == v && nm_plays(x, v)) {
                S.same.set(i, strf("No Mercy's %d plays WrestleMania 2000's %d's animations already", v, wmv)); continue;
            }
            S.ids.set(i, Id{ strf("%s@%d", x->id.c_str(), on), wmv, v, on, why });
            if (count) { x->who.insert(sid); x->use.add(on); }
        }
    }

    // wmlib.py variants
    OMap<Var> variants(const std::string& sid, const OMap<Id>& ids) {
        Mapped& M = maps.at(sid);
        OMap<Var> out;
        for (auto& [e, steps] : nm_steps) {
            auto wa = M.wm_at.find(e);
            int m = wa == M.wm_at.end() ? NONE : wa->second;
            const Id* id = ids.find(e);
            int v = id ? id->on : M.slots.at(e).m;
            if (m == NONE || m == 0 || m == 0xFFFF || v == 0 || v == 0xFFFF) continue;
            std::map<int, int> wsteps;
            auto ws = wm_steps.find(wm_slot_inv(e));
            if (ws != wm_steps.end()) for (auto& [d_, k, st] : ws->second) wsteps[k] = st;
            for (auto& [d, k, st] : steps) {
                int nv = v + st * k;
                if (!wsteps.count(k)) { out.set(d, Var{ e, k, NONE, nv, nv, "WrestleMania 2000's slot makes no such entry: No Mercy's kept" }); continue; }
                int wv = m + wsteps[k] * k;
                Var r{ e, k, wv, nv, nv, "" };
                if (wv >= (int)WM1.size() || at(WM1, wv) <= 0) {
                    bool no_nm = !(nv >= 0 && nv < (int)NM1.size()) || NM1[nv] <= 0;
                    r.why = no_nm ? "none" : strf("WrestleMania 2000 has no step %d of this move (its %d has no animation): No Mercy's %d kept", wv % 10, wv, nv);
                    out.set(d, r); continue;
                }
                LibMove* x = lib_move(wv);
                if (!x) { r.why = strf("WrestleMania 2000's %d: %s", wv, none_of(wv, "no library move").c_str()); out.set(d, r); continue; }
                auto want = want_of(x);
                int on = nv;
                if (!(nv >= 0 && nv < (int)NM1.size()) || NM1[nv] <= 0 || !nm_rec(nv) || nm_shape(nv) != want) {
                    std::vector<int> c;
                    for (int b = 0; b < (int)NM1.size() - 9; b += 10) {
                        int s = b + st * k;
                        if (fits(e, b) && s < (int)NM1.size() && at(NM1, s) > 0 && nm_rec(s) && nm_shape(s) == want) c.push_back(b);
                    }
                    if (c.empty()) {
                        r.why = strf("no No Mercy move of slot %d's kind has a step %d that goes on as WrestleMania 2000's %d does: No Mercy's %d kept", e, k * st, wv, nv);
                        out.set(d, r); continue;
                    }
                    auto keyf = [&](int b) { return std::make_tuple(same_steps(m - m % 10, b), (int)in_can(e, b), -std::abs(b - (v - v % 10))); };
                    int bb = c[0]; auto best = keyf(bb);
                    for (size_t j = 1; j < c.size(); j++) { auto kk = keyf(c[j]); if (kk > best) { best = kk; bb = c[j]; } }
                    on = bb + st * k;
                }
                if (on == nv && nm_plays(x, nv)) { r.why = "same"; out.set(d, r); continue; }
                r.on = on; r.why = "library"; r.x = x;
                out.set(d, r);
            }
        }
        return out;
    }

    // wmlib.py records: WrestleMania 2000's record for its move, No Mercy's way, where it says otherwise
    Rec records(int wm_move, int nm_move) const {
        const uint8_t* a = wm_rec(wm_move); const uint8_t* b = nm_rec(nm_move);
        Rec out;
        if (!a || !b) return out;
        for (auto& [k, t] : recmap) {
            int v;
            if (!t) v = a[k];
            else { auto it = t->find(a[k]); if (it == t->end()) continue; v = it->second; }
            if (v != b[k]) out.push_back({ k, v });
        }
        return out;
    }

    // wmlib.py slot_ids
    SlotIds slot_ids(const std::string& sid, const std::map<int, HowT>& how, bool count) {
        SlotIds S;
        base_ids(sid, how, count, S);
        if (is_ported(sid)) return S;
        Mapped& M = maps.at(sid);
        for (int i = 0; i < (int)M.slots.size(); i++) {
            auto wa = M.wm_at.find(i);
            if (wa == M.wm_at.end()) continue;
            int m = wa->second;
            if (m == 0 || m == 0xFFFF || nm_derived_entries.count(i)) continue;
            if (n_can_moves(i) == 1) continue;              // (an engine slot: kept)
            auto hi = how.find(i);
            std::string h = hi == how.end() ? "animation" : hi->second.how;
            Rec r;
            if (const Id* id = S.ids.find(i)) r = records(m, id->on);
            else if ((S.same.has(i) || !not_same(h)) && M.slots[i].m != 0 && M.slots[i].m != 0xFFFF) r = records(m, M.slots[i].m);
            else continue;
            if (!r.empty()) S.recs[i] = r;
        }
        OMap<Var> vars = variants(sid, S.ids);
        for (auto& [d, st] : vars.items) {
            Rec r;
            if (st.why == "library") {
                LibMove* x = st.x;
                std::string h = strf("step %d of slot %d's WrestleMania 2000 %d", st.wv % 10, st.base, st.wv - st.wv % 10);
                if (st.on != st.nv) h += strf("; on %d (No Mercy's %d has no such step)", st.on, st.nv);
                S.ids.set(d, Id{ strf("%s@%d", x->id.c_str(), st.on), st.wv, st.nv, st.on, h });
                if (count) { x->who.insert(sid); x->use.add(st.on); }
                r = records(st.wv, st.on);
            } else if (st.why == "same") {
                S.same.set(d, strf("No Mercy's %d plays WrestleMania 2000's %d's animations already (step %d of slot %d)", st.nv, st.wv, st.wv % 10, st.base));
                r = records(st.wv, st.nv);
            } else if (st.why != "none") S.kept.set(d, st.why);
            if (!r.empty()) S.recs[d] = r;
        }
        return S;
    }

    // ---- set up (Library.__init__ and the modules it imports) ----------------------------------------------------------
    void init(const fs::path& ri_data, const fs::path& wm_wrestlers) {
        init_base(ri_data, R.files("wm2000"));
        wrom = R.rom("wm2000");
        init_library(wm_wrestlers);
    }
    // what port_wm_moveset needs: the game's files (files: WrestleMania 2000's, or a mod's of it -- Badd Blood), No Mercy's
    // (c2hands 2026-11-19) wm_optional: No Mercy's part alone when WrestleMania 2000 isn't there (the built-in ports' tables
    // without it: ri_ports -- its men's rows zero); then nothing of WrestleMania 2000's may be asked for
    void init_base(const fs::path& ri_data, const RomFiles* files, bool wm_optional = false) {
        W = files; WH = R.files("wm2000"); N = R.files("nomercy"); nrom = R.rom("nomercy");
        // (arenasplit 2026-11-24) Badd Blood without WrestleMania 2000: it is a game of WrestleMania 2000's engine, its files
        // laid out as WrestleMania 2000's -- its own files where WrestleMania 2000's were read (the animations' hashes outside
        // its own range), and its own code (its Select's image, bb_vsel) where WrestleMania 2000's unpacked the moves
        bb_alone = !WH && W && W == R.files("baddblood");
        if (bb_alone) WH = W;
        const bool wm = W && WH;
        if (!N || (!wm && !wm_optional)) fail("wmmoves: the WrestleMania 2000 and No Mercy ROMs are needed");
        // the tables
        if (wm) { WM1 = s16s(wfile(0x3AE)); WM2 = s16s(wfile(0x3AF)); }
        NM2 = s16s((*N)(0x1F1));
        if (wm) wrec = wfile(WM_MOVE_RECS);
        nrec = (*N)(NM_MOVE_RECS);
        if (wm) WM_NAMES = names_of(*W, { 0x95, 0x96, 0x97 }, 0x94);
        index_target_animations(*N);
        for (auto& [k, v] : move_names(R, ri_data / "names_index.json").nomercy) vnames[k] = utf8_to_latin1(v);
        // No Mercy at its Select (mkroster.py van / EV), its packing's lists (slot_lists, CAN), its movesets (van_sets)
        Bytes van = make_image("van_sel", ri_data / "loadmaps", R);
        put_be32(&van[0x5EFC], 0x27BDFFE0); put_be32(&van[0x5F00], 0xAFB00010);   // (the rig's hook out of the game's unpack)
        EV = std::make_unique<Emu>(van);
        Emu& E = *EV;
        read_target_slots(E);
        uint32_t vm = E.r32(0x80047E94);
        for (int o = 0; o < 84; o++) van_sets.push_back(o == 14 ? Bytes() : E.rbytes(vm + o * 0xD8, 0xD8));
        if (wm) wm2k_ram = make_image(bb_alone ? "bb_vsel" : "wm2k_ram", ri_data / "loadmaps", R);   // (WrestleMania 2000's own code unpacks the moves files)
    }
    void index_target_animations(const RomFiles& target) {
        NM1 = s16s(target(0x1F0));
        NM_NAMES = names_of(target, { 0x6A, 0x6B, 0x6C, 0x6D, 0x6E }, 0x69);
        for (uint32_t k = NM_ANIM0; k < NM_ANIM0 + NM_ANIM_N; k++) {
            const Bytes* b = target.get(k);
            if (b) by_hash.emplace(md5_hex(*b), (int)k);
        }
        for (int m = 0; m < (int)NM1.size() - 9; m += 10)
            index[std::vector<int>(NM1.begin() + m, NM1.begin() + m + 10)].push_back(m);
    }
    void read_target_slots(const Emu& E, int layout = 0) {
        constexpr int SLOT_COUNT = 292, CATEGORY_LIMIT = (0x80045500u - 0x800442E4u) / 2;
        LAYOUT.clear();
        CAN.clear();
        CAN_kind.clear();
        VALS.clear();
        size_t remaining_entries = 1u << 20;
        uint32_t lay = E.r32(0x800442DC + 4 * layout);
        for (uint32_t p = lay; sx16(E.r16(p)) != -1; p += 10) {
            const int slot = sx16(E.r16(p));
            if (slot < 0 || slot >= SLOT_COUNT || LAYOUT.size() >= SLOT_COUNT) fail("wmmoves: invalid target slot layout");
            std::vector<int> cs;
            for (int i = 0; i < 4; i++) {
                const int category = sx16(E.r16(p + 2 + 2 * i));
                if (category < 0 || category >= CATEGORY_LIMIT) fail("wmmoves: invalid target slot category");
                cs.push_back(category);
            }
            LAYOUT.push_back({ slot, std::move(cs) });
        }
        if (LAYOUT.empty()) fail("wmmoves: the target slot layout is empty");
        int ncat = 0; for (auto& [s, cs] : LAYOUT) for (int c : cs) ncat = std::max(ncat, c + 1);
        for (int c = 0; c < ncat; c++) {
            int w = sx16(E.r16(0x800442E4 + 2 * c));
            if (w < 0 || w > 16 || (1u << w) > remaining_entries) fail("wmmoves: invalid target slot list size");
            remaining_entries -= 1u << w;
            uint32_t t = E.r32(0x80045500 + 4 * c);
            std::vector<int> v; for (int k = 0; k < (1 << w); k++) v.push_back(E.r16(t + 2 * k));
            VALS.push_back(v);
        }
        for (auto& [s, cs] : LAYOUT) {
            PySet S;
            for (int c : cs) for (int v : VALS[c]) S.add(v);
            CAN[s] = S;
            std::vector<int> kind; for (int v : S.order()) if (v != 0 && v != 0xFFFF) kind.push_back(v);
            std::sort(kind.begin(), kind.end());
            CAN_kind[s] = kind;
        }
    }
    void init_library(const fs::path& wm_wrestlers) {
        // the 58 men (wmlib.py men: the fixes by roster index)
        std::vector<fs::path> ps;
        note_listing(wm_wrestlers);     // (packstamp 2026-11-27: a fix added here changes the library -- its pack's format stamp)
        for (auto& de : fs::directory_iterator(wm_wrestlers))
            if (de.path().extension() == ".json" && de.path().filename().string().find(".photo") == std::string::npos) ps.push_back(de.path());
        std::sort(ps.begin(), ps.end());
        for (auto& p : ps) {
            Bytes t = read_file(p);
            auto j = nlohmann::ordered_json::parse(std::string(t.begin(), t.end()));
            if (!j.contains("string_id") || !j.contains("wm2000")) continue;
            who_.push_back({ j["string_id"].get<std::string>(), j["wm2000"]["roster_index"].get<int>(),
                             j["moveset"]["reference_ordinal"].get<int>(), is_ported(j["string_id"].get<std::string>()) });
        }
        std::stable_sort(who_.begin(), who_.end(), [](const Who& a, const Who& b) { return a.roster_index < b.roster_index; });
        roster = wm_roster(wm_main_ram(*wrom));
        roster_img = wm_roster(wm2k_ram);
        // ---- Library.__init__ ----
        anims_init();
        std::set<int> used;
        for (auto& w : who_) {
            const WmRecord& e = roster.at(w.roster_index);
            for (auto& s : wm_unpack(e.moves, e.abilities).first) if (s.m != 0 && s.m != 0xFFFF) used.insert(s.m - s.m % 10);
        }
        for (int b : used) if (nm_move(b).empty()) bases.push_back(b);
        for (int b : bases) lib_move(b);
        nm_steps = steps_of(derived_table(*nrom)); wm_steps = steps_of(derived_table(*wrom));
        for (auto& [e, st] : nm_steps) for (auto& s : st) nm_derived_entries.insert(s[0]);
        record_map();
        size_t n_base = lib.size();
        for (auto& w : who_) {
            if (w.ported) continue;
            const WmRecord& e = roster.at(w.roster_index);
            Mapped& M = mapped(w.sid, e.moves, e.abilities, w.reference_ordinal);
            SlotIds S; base_ids(w.sid, M.how, false, S);
            OMap<Var> vars = variants(w.sid, S.ids);
            for (auto& [d, st] : vars.items) if (st.wv != NONE && st.why == "library") lib_move(st.wv);
        }
        n_steps_lib = lib.size() - n_base;
    }

    // wmlib.py record_map: WrestleMania 2000's move record byte -> No Mercy's, bytes 0 .. 0x11
    void record_map(int min_n = 4, double share = 0.9, double ident = 0.99, int nbytes = 0x12) {
        std::vector<std::pair<int, int>> P;
        for (int b = 0; b < (int)WM1.size() - 9; b += 10) {
            std::vector<int> c = nm_move(b);
            if (c.empty()) continue;
            for (int k = 0; k < 10; k++)
                if (WM1[b + k] > 0 && wm_rec(b + k) && nm_rec(c[0] + k)) P.push_back({ b + k, c[0] + k });
        }
        for (int k = 0; k < nbytes; k++) {
            size_t eq = 0;
            for (auto& [a, b] : P) eq += wm_rec(a)[k] == nm_rec(b)[k];
            if ((double)eq >= ident * (double)P.size()) { recmap.push_back({ k, std::nullopt }); continue; }
            std::vector<std::pair<int, OrderedCounter<int>>> by;      // (defaultdict, first-insertion order)
            for (auto& [a, b] : P) {
                int wv = wm_rec(a)[k];
                auto it = std::find_if(by.begin(), by.end(), [&](auto& x) { return x.first == wv; });
                if (it == by.end()) { by.push_back({ wv, {} }); it = by.end() - 1; }
                it->second.add(nm_rec(b)[k]);
            }
            std::map<int, int> t;
            for (auto& [v, c] : by) {
                long sum = 0, top = 0;
                for (auto& [x, n] : c.items) { sum += n; top = std::max(top, n); }
                if (sum >= min_n && (double)top >= share * (double)sum) t[v] = c.most();
            }
            recmap.push_back({ k, t });
        }
        rec_pairs = P.size();
    }

    // ---- revenge\game.py pack_plain (= baddblood\game.py pack_moveset) ----------------------------------------------
    std::pair<Bytes, int> pack_plain(const std::vector<Slot>& slots, const std::vector<int>& ab, int ref_ord) {
        auto rslots = van_unpacked(ref_ord).first;
        std::vector<Slot> fixed;
        for (int i = 0; i < (int)slots.size(); i++) {
            Slot s = slots[i];
            if (CAN.count(i) && !CAN.at(i).has(s.m)) s.m = rslots[i].m;
            fixed.push_back(s);
        }
        Bytes packed;
        for (int t = 0; t < 4; t++) {
            packed = nm_pack(fixed, ab);
            auto back = nm_unpack(packed.data(), packed.data() + 0xB8).first;
            std::vector<int> bad;
            for (int i = 0; i < 292; i++) if (!(back[i] == fixed[i])) bad.push_back(i);
            if (bad.empty()) break;
            for (int i : bad) fixed[i] = rslots[i];
        }
        int n = 0;
        for (size_t i = 0; i < fixed.size() && i < slots.size(); i++) n += !(fixed[i] == slots[i]);
        return { packed, n };
    }

    // ---- fixes2.py win_pose's table: where No Mercy's movesets (nm_sets.pkl: ordinals 0..83 but 14) hold each taunt ------
    void make_taunts() {
        if (taunts_made) return;
        for (int o = 0; o < 84; o++) {
            if (van_sets[o].empty()) continue;
            auto& s = van_unpacked(o).first;
            for (int k = 224; k < 236; k++) if (s[k].m != 0 && s[k].m != 0xFFFF) taunt_slots[s[k].m].insert(k);
        }
        taunts_made = true;
    }
};

// ---- ABOUT (wmlib.py): moves.json's "about" --------------------------------------------------------------------------
static const char* const ABOUT =
    "his moveset, slot by slot: WrestleMania 2000's moves file mapped to No Mercy's moves (gen/mkroster.py "
    "port_wm_moveset: by the very animation, then by name, else a stand-in or his reference's); a slot whose "
    "WrestleMania 2000 move No Mercy has no move for names it in the built-in WrestleMania 2000 library "
    "(\"wm2000:<its move>@<the No Mercy move it's played on>\": %d of his slots, the later steps of his moves -- a "
    "grapple's variants, the entries after it -- included; tools\\handlers\\wmlib.py); \"records\": WrestleMania "
    "2000's own record values (damage, timing) for the slots that play its moves, where its record says otherwise";

static std::string hex_of(const Bytes& b) {
    static const char* H = "0123456789abcdef";
    std::string s; for (uint8_t c : b) { s += H[c >> 4]; s += H[c & 15]; }
    return s;
}
static ojson rec_json(const std::vector<std::pair<int, int>>& r) {
    ojson o = ojson::object(); for (auto& [k, v] : r) o[std::to_string(k)] = v; return o;
}

WmMoveLib::WmMoveLib(Roms& R, const fs::path& ri_data_dir, const fs::path& wm_wrestlers_dir) : p_(std::make_unique<Impl>(R)) {
    p_->init(ri_data_dir, wm_wrestlers_dir);
}
WmMoveLib::~WmMoveLib() = default;
const std::vector<WmMoveLib::Who>& WmMoveLib::who() const { return p_->who_; }

// wm2k_import.py one() (the moveset's part) + wm2k_refresh.py
WmMoves WmMoveLib::man(const std::string& sid, const WmRecord& e, int ref) {
    Impl& I = *p_;
    Impl::Mapped& M = I.mapped(sid, e.moves, e.abilities, ref);
    Impl::SlotIds S = I.slot_ids(sid, M.how, false);
    // the packed moveset as the old slot rule had it (PLACED_WAS), packed by the game's code (pack_moveset)
    std::vector<Slot> pack_slots = M.slots;
    for (auto& [i, s] : M.placed_was) pack_slots[i] = s;
    auto [packed, fell] = I.pack_plain(pack_slots, M.ab, ref);
    // moves.json's slots (slots_with_ids) and abilities
    struct JS { std::string id; Slot s; };
    std::vector<JS> js;
    for (auto& s : M.slots) js.push_back({ "", s });
    for (auto& [i, id] : S.ids.items) js[i].id = id.id;
    std::vector<int> abil = M.ab;
    WmMoves out; out.fell = fell;
    // ---- wm2k_refresh.py: his stance WrestleMania 2000's (ability 1), his winning taunt a standing one ----
    const WmRecord& ri = I.roster_img.at(e.k);                 // (the refresh reads the roster from wm2k.py's RAM image)
    int wab1 = I.wm_unpack(ri.moves, ri.abilities).second[1];
    auto pab = I.nm_unpack(packed.data(), packed.data() + 0xB8).second;
    if (pab[1] != wab1) {
        // fixes2.py repack_abilities: the moves' bytes as they are, the abilities packed again
        auto un = I.nm_unpack(packed.data(), packed.data() + 0xB8);
        std::vector<int> nab = pab; nab[1] = wab1;
        Bytes nb(packed.begin(), packed.begin() + 0xB8);
        Bytes pk = I.nm_pack(un.first, nab);
        nb.insert(nb.end(), pk.begin() + 0xB8, pk.end());
        auto back = I.nm_unpack(nb.data(), nb.data() + 0xB8);
        if (back.second != nab || !(back.first == un.first)) fail("%s: the packing changes his abilities", sid.c_str());
        out.stance_note = strf("ability 1 (his stance) %d, WrestleMania 2000's own for him -- was %d, his reference's "
                               "(2026-11-15, wm2k_refresh.py)", wab1, pab[1]);
        packed = nb;
        if (!abil.empty()) abil[1] = wab1;
    }
    // fixes2.py win_pose
    I.make_taunts();
    {
        JS& w = js[235];
        int m = w.id.empty() ? w.s.m : NONE;
        if (!w.id.empty() && w.id.find('@') != std::string::npos) {
            std::string t = w.id.substr(w.id.find('@') + 1);
            m = (int)py_int(t.substr(0, t.find('/')));
        }
        auto ts = I.taunt_slots.find(m);
        if (m != NONE && ts != I.taunt_slots.end() && ts->second == std::set<int>{ 232 }) {
            for (int s : { 228, 229, 230 }) {
                JS& o = js[s];
                if (!o.id.empty() || (o.s.m != 0 && o.s.m != 0xFFFF)) {
                    std::string old = w.id.empty() ? std::to_string(w.s.m) : w.id;
                    std::string nw = o.id.empty() ? std::to_string(o.s.m) : o.id;
                    w.id = o.id; w.s.m = o.s.m;
                    out.win_pose_note = strf("winning taunt (slot 235): %s was a turnbuckle taunt (No Mercy has it only in slot 232) -- "
                                             "now his own standing taunt, %s (2026-11-15)", old.c_str(), nw.c_str());
                    break;
                }
            }
        }
    }
    // moves.json (wm2k_import.py moves_json, then the refresh's json.dump of it)
    ojson j = ojson::object();
    j["about"] = strf(ABOUT, (int)S.ids.size());
    ojson sl = ojson::array();
    for (auto& s : js) {
        ojson a = ojson::array();
        if (s.id.empty()) a.push_back(s.s.m); else a.push_back(s.id);
        a.push_back(s.s.f2); a.push_back(s.s.f3); a.push_back(s.s.f4);
        sl.push_back(a);
    }
    j["slots"] = sl;
    j["abilities"] = abil;
    if (!S.recs.empty()) {
        ojson r = ojson::object();
        for (auto& [i, v] : S.recs) r[std::to_string(i)] = rec_json(v);
        j["records"] = r;
    }
    out.moves_json = py_dumps(j);
    out.packed_hex = hex_of(packed);
    return out;
}

// wmlib.py build + Library.write
void WmMoveLib::write_lib(const fs::path& out) {
    Impl& I = *p_;
    for (auto& x : I.lib) { x->who.clear(); x->use = OrderedCounter<int>(); }
    struct Row { bool ported; Impl::SlotIds S; std::map<int, Impl::HowT> how; };
    std::vector<std::pair<std::string, Row>> rows;
    for (auto& w : I.who_) {
        if (w.ported) { rows.push_back({ w.sid, Row{ true, {}, {} } }); continue; }
        const WmRecord& e = I.roster.at(w.roster_index);
        Impl::Mapped& M = I.mapped(w.sid, e.moves, e.abilities, w.reference_ordinal);
        rows.push_back({ w.sid, Row{ false, I.slot_ids(w.sid, M.how, true), M.how } });
    }
    // ---- the animations, one copy each ----
    std::map<int, uint32_t> anim_ix; std::vector<int> anims;
    auto anim_of = [&](int c) { auto it = anim_ix.find(c); if (it != anim_ix.end()) return it->second; uint32_t n = (uint32_t)anims.size(); anim_ix[c] = n; anims.push_back(c); return n; };
    for (auto& xp : I.lib) {
        auto& x = *xp;
        x.pair_ix = anim_of(x.key[0]); anim_of(x.key[1]);
        if (anim_ix[x.key[1]] != x.pair_ix + 1) { x.pair_ix = (uint32_t)anims.size(); anims.push_back(x.key[0]); anims.push_back(x.key[1]); }
        if (x.has_cont) {
            std::vector<long> ix;
            bool all = true;
            for (size_t k = 2; k < x.key.size(); k++) { auto it = anim_ix.find(x.key[k]); if (it == anim_ix.end()) { all = false; ix.push_back(-1); } else ix.push_back(it->second); }
            bool run = all; for (size_t k = 0; all && k < ix.size(); k++) run = run && ix[k] == ix[0] + (long)k;
            if (run) x.block_ix = (uint32_t)ix[0];
            else { x.block_ix = (uint32_t)anims.size(); for (size_t k = 2; k < x.key.size(); k++) anims.push_back(x.key[k]); }
        } else x.block_ix = 0xFFFFFFFF;
        x.base = x.use.items.empty() ? 0 : x.use.most();
    }
    // (2026-11-20, revmoves) A double team's third animation, the man's (No Mercy asks the lead's move for file + 2:
    // wrestler_state_133_double_teamed_man): WrestleMania 2000 has it after the pair, as No Mercy does (its 4190: 0x2675 /
    // 76 the two men, 77 the man). For a move usually played in a double team's place (No Mercy's lists of entries 163-165),
    // a copy after every other animation, named in the extension after the data (ri_movelib.cpp's; wmlib.py the same).
    struct More { uint32_t row, first, n; };
    std::vector<More> more;
    for (size_t k = 0; k < I.lib.size(); k++) {
        auto& x = *I.lib[k];
        bool dt = false;
        for (int e : { 163, 164, 165 }) dt = dt || (x.base && I.in_can(e, x.base));
        if (!dt || !I.ok(x.fa + 2)) continue;
        more.push_back({ (uint32_t)k, (uint32_t)anims.size(), 1 });
        anims.push_back(I.get(x.fa + 2));
    }
    // ---- movelib_wm2000.bin: revlib.py's layout (NMMOVLIB 1) ----
    Bytes strings, data, mv, an;
    auto le32 = [](Bytes& b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i))); };
    auto le16 = [](Bytes& b, uint32_t v) { b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8)); };
    for (auto& x : I.lib) {
        uint32_t off = (uint32_t)strings.size();
        strings.insert(strings.end(), x->id.begin(), x->id.end()); strings.push_back(0);
        le32(mv, off); le16(mv, (uint32_t)x->base); le16(mv, 0); le32(mv, x->pair_ix); le32(mv, x->block_ix);
    }
    for (int c : anims) {
        const Bytes& b = *I.contents[c].first; const Bytes& rec = I.contents[c].second;
        le32(an, (uint32_t)data.size()); le32(an, (uint32_t)b.size()); an.insert(an.end(), rec.begin(), rec.end());
        data.insert(data.end(), b.begin(), b.end());
        data.resize(data.size() + ((8 - b.size() % 8) % 8), 0);
    }
    Bytes ms = mv; ms.insert(ms.end(), strings.begin(), strings.end());
    uint32_t stamp = (uint32_t)std::stoul(md5_hex(ms).substr(0, 8), nullptr, 16);
    Bytes blob = { 'N', 'M', 'M', 'O', 'V', 'L', 'I', 'B' };
    for (uint32_t v : { 1u, (uint32_t)I.lib.size(), (uint32_t)anims.size(), stamp, (uint32_t)strings.size(), (uint32_t)data.size() }) le32(blob, v);
    for (Bytes* p : { &mv, &an, &strings, &data }) blob.insert(blob.end(), p->begin(), p->end());
    if (!more.empty()) {                             // (2026-11-20, revmoves: the extension)
        for (char c : std::string("NMLIBX01")) blob.push_back((uint8_t)c);
        le32(blob, (uint32_t)more.size());
        for (auto& m : more) { le32(blob, m.row); le32(blob, m.first); le32(blob, m.n); }
    }
    fs::create_directories(out);
    write_file(out / "movelib_wm2000.bin", blob);
    // ---- move_lib_wm2000.json ----
    ojson L = ojson::object();
    for (size_t k = 0; k < I.lib.size(); k++) {
        auto& x = *I.lib[k];
        std::vector<int> fs_ = { x.fa, x.fa + 1 }; fs_.insert(fs_.end(), x.cont.begin(), x.cont.end());
        ojson o = ojson::object();
        o["place"] = (int)k + 1; o["base"] = x.base; o["wm_move"] = x.b;
        o["name"] = latin1_to_utf8(Impl::get_name(I.WM_NAMES, x.b));
        o["same_as"] = x.same_as;
        ojson f = ojson::array(), nf = ojson::array();
        for (int c : fs_) {
            f.push_back(strf("0x%04X", c));
            auto it = I.nm_of.find(c);
            if (it != I.nm_of.end()) nf.push_back(strf("0x%04X", it->second)); else nf.push_back(nullptr);
        }
        o["files"] = f; o["no_mercy_files"] = nf; o["goes_on"] = x.has_cont;
        ojson w = ojson::array(); for (auto& s : x.who) w.push_back(s);
        o["who"] = w;
        long n = 0; for (auto& [v, c] : x.use.items) n += c;
        o["n_slots"] = n;
        L[x.id] = o;
    }
    // (json.dump(indent=1) into a file opened in text mode on Windows, as wmlib.py writes them: each new line CR LF)
    auto crlf = [](const std::string& s) { std::string o; for (char c : s) { if (c == 10) o += (char)13; o += c; } return o; };
    PyDump h1; h1.indent = 1;
    write_file(out / "move_lib_wm2000.json", crlf(py_dumps(L, h1)));
    // ---- rows_wm2000.json ----
    ojson RJ = ojson::object();
    for (auto& [sid, r] : rows) {
        ojson o = ojson::object();
        o["ported"] = r.ported;
        ojson ids = ojson::object(), kept = ojson::object(), same = ojson::object(), recs = ojson::object(), hd = ojson::object();
        for (auto& [i, v] : r.S.ids.items) {
            ojson x = ojson::object(); x["id"] = v.id; x["wm"] = v.wm; x["was"] = v.was; x["on"] = v.on; x["how"] = v.how;
            ids[std::to_string(i)] = x;
        }
        for (auto& [i, v] : r.S.kept.items) kept[std::to_string(i)] = v;
        for (auto& [i, v] : r.S.same.items) same[std::to_string(i)] = v;
        for (auto& [i, v] : r.S.recs) recs[std::to_string(i)] = rec_json(v);
        for (auto& [i, H] : r.how) if (not_same(H.how)) { ojson x = ojson::object(); x["wm"] = H.wmv; x["nm"] = H.nmv; x["how"] = H.how; hd[std::to_string(i)] = x; }
        o["ids"] = ids; o["kept"] = kept; o["same"] = same; o["records"] = recs; o["handler"] = hd;
        RJ[sid] = o;
    }
    write_file(out / "rows_wm2000.json", crlf(py_dumps(RJ, h1)));
}

// ---- Badd Blood's men (baddblood\game.py moveset + pack_moveset, imports2.py moves_json) -----------------------------------
const char* const VADER_MOVES_ABOUT = "his moveset, slot by slot: Badd Blood's moves file mapped to No Mercy's moves (gen/mkroster.py "
                                      "port_wm_moveset, by animation, then by name, else a stand-in or Viscera's)";
const char* const GOLDUST_MOVES_ABOUT = "his moveset, slot by slot: Badd Blood's Goldust's moves file mapped to No Mercy's moves "
                                        "(gen/mkroster.py port_wm_moveset)";
WmPortedMoveset baddblood_moveset(Roms& R, const fs::path& ri_data_dir, const WmRecord& e, int ref, const std::string& key,
                                  const std::string& about) {
    const RomFiles* bb = R.files("baddblood");
    if (!bb) fail("wmmoves: the Badd Blood ROM isn't there");
    WmMoveLib::Impl I(R);
    I.init_base(ri_data_dir, bb);
    std::vector<std::string> rep; std::vector<Slot> slots; std::vector<int> ab;
    I.port_wm_moveset(key, e.moves, e.abilities, ref, rep, slots, ab);
    auto [packed, fell] = I.pack_plain(slots, ab, ref);
    ojson j = ojson::object();
    j["about"] = about;
    ojson sl = ojson::array();
    for (auto& s : slots) sl.push_back(ojson::array({ s.m, s.f2, s.f3, s.f4 }));
    j["slots"] = sl; j["abilities"] = ab;
    return { py_dumps(j), hex_of(packed), fell };
}


ojson saturday_night_move_candidates(Roms& R, const fs::path& data, const SaturdayNightRom& source,
                                   const MovesetUnpacked& moveset) {
    const RomFiles* target = R.files("nomercy");
    const GameInfo& profile = *game_info("nomercy");
    if (!target || sha1_hex(target->rom()) != profile.sha1) fail("Saturday Night preview needs No Mercy USA Rev 1");
    Bytes map;
    if (!read_file_if(data / "loadmaps" / "van_sel.json", map, 1u << 20))
        fail("Saturday Night: missing or oversized No Mercy Select load map");
    // The packing lists are part of the static Select image. The target's roster and costume routines aren't needed.
    Emu emu(image_from_map(std::string(map.begin(), map.end()), R), true);
    WmMoveLib::Impl index(R);
    index.read_target_slots(emu);
    index.index_target_animations(*target);
    index.NM2 = WmMoveLib::Impl::s16s((*target)(0x1F1));
    index.nrec = (*target)(NM_MOVE_RECS);
    index.WM1 = WmMoveLib::Impl::s16s(source.file(0x3AE));
    index.WM2 = WmMoveLib::Impl::s16s(source.file(0x3AF));
    index.wrec = source.file(WM_MOVE_RECS);
    index.WM_NAMES = WmMoveLib::Impl::names_of([&](uint32_t file) { return source.file(file); }, { 0x95, 0x96, 0x97 }, 0x94);

    std::map<int, int> translated;
    auto translate = [&](int animation) {
        if (animation <= 0) return animation;
        const auto cached = translated.find(animation);
        if (cached != translated.end()) return cached->second;
        const uint32_t file = animation + 0x19DB;
        const Bytes bytes = source.file(file);
        const auto match = index.by_hash.find(md5_hex(bytes));
        int result = NONE;
        if (match != index.by_hash.end() && bytes == (*target)(match->second)) result = match->second - 0x3322;
        return translated.emplace(animation, result).first->second;
    };

    // These primary files differed from retail WM2000 in the archived research. They are never sourced from retail here.
    constexpr uint32_t CHANGED[] = { 0x2796, 0x27C6 };
    std::map<std::string, unsigned> counts;
    ojson rows = ojson::array();
    int empty = 0;
    for (int i = 0; i < (int)moveset.first.size(); i++) {
        const MoveSlot& slot = moveset.first[i];
        if (slot.m == 0 || slot.m == 0xFFFF) { empty++; continue; }
        const int base = slot.m - slot.m % 10;
        const bool mapped = !in_wm_block(i) || WM_SLOT.count(i);
        const int to = wm_slot(i);
        const auto source_name = WmMoveLib::Impl::get_name(index.WM_NAMES, base);
        const auto exact = index.animation_matches(slot.m, translate);
        std::vector<int> legal, compatible, names;
        if (mapped) {
            const uint8_t* record = index.wm_rec(slot.m);
            const uint8_t* next = index.wm_rec(slot.m + 1);
            const bool continues = record && (be32(record + 0x1C) & GOES_ON);
            const bool next_continues = continues && next && (be32(next + 0x1C) & GOES_ON);
            for (int id : exact) {
                if (!index.in_can(to, id)) continue;
                legal.push_back(id);  // exact membership in the target packer's list
                const uint8_t* candidate = index.nm_rec(id);
                if (record && candidate && record[3] == candidate[3] &&
                    index.nm_shape(id) == std::pair{ continues, next_continues }) compatible.push_back(id);
            }
        }
        if (exact.empty() && !source_name.empty()) {
            const std::string lower = py_lower(source_name);
            for (const auto& [id, name] : index.NM_NAMES)
                if (py_lower(name) == lower) names.push_back(id + slot.m % 10);
        }

        std::set<uint32_t> changed;
        for (int k = base; k < base + 10 && k < (int)index.WM1.size(); k++) {
            const uint32_t f = index.WM1[k] + 0x19DB;
            if (std::find(std::begin(CHANGED), std::end(CHANGED), f) != std::end(CHANGED)) changed.insert(f);
        }
        const bool flags_fit = (slot.f2 | slot.f3 | slot.f4) <= 1;
        const char* status;
        if (!mapped || index.CAN.count(to) == 0) status = "no_target_slot";
        else if (compatible.size() == 1 && flags_fit) status = "unique_slot_and_record_candidate";
        else if (compatible.size() > 1) status = "ambiguous_slot_and_record_candidates";
        else if (!compatible.empty()) status = "flags_outside_target_bit_width";
        else if (!legal.empty()) status = "move_kind_or_continuation_needs_review";
        else if (!exact.empty()) status = "animation_candidates_outside_slot_list";
        else if (!names.empty()) status = "name_only_candidate";
        else status = "unresolved";
        counts[status]++;
        rows.push_back({ { "source_slot", i }, { "target_slot", mapped ? ojson(to) : ojson(nullptr) },
            { "source_move_id", slot.m }, { "source_name", latin1_to_utf8(source_name) }, { "status", status },
            { "animation_candidate_ids", exact }, { "slot_legal_animation_ids", legal },
            { "record_shape_candidate_ids", compatible }, { "name_only_candidate_ids", names },
            { "references_changed_primary_files", changed }, { "flags_fit_target_bits", flags_fit } });
    }
    return {
        { "status", "candidates_only" }, { "asset_resolution", "usa_1_0_file_table" },
        { "target_sha1", profile.sha1 }, { "slot_status_counts", counts }, { "empty_or_sentinel", empty },
        { "changed_primary_animation_file_ids_from_research", CHANGED }, { "slots", rows },
        { "needs_validation", { "runtime_overrides", "move_properties", "flag_meanings", "abilities", "finisher_and_taunts", "library_and_round_trip" } },
    };
}

struct WmHackMoveConverter::State {
    WmMoveLib::Impl index;
    const WmHackRom& source;
    std::map<uint32_t, Bytes> source_files;
    Bytes source_ram;
    std::map<int, std::vector<std::array<int, 3>>> source_steps, target_steps;
    std::map<int, std::string> stable_ids;
    std::map<std::tuple<int, int, int, int, int, int>, bool> slot_roundtrips;
    int layout = -1;

    State(Roms& roms, const fs::path& data, const WmHackRom& src)
        : index(roms), source(src), source_ram(src.ram_image()) {
        auto& I = index;
        I.N = roms.files("nomercy");
        if (!I.N || sha1_hex(I.N->rom()) != game_info("nomercy")->sha1)
            fail("%s: moveset conversion needs No Mercy USA Rev 1", source.title());
        I.read_wm_file = [this](uint32_t id) -> const Bytes& {
            if (auto it = source_files.find(id); it != source_files.end()) return it->second;
            return source_files.emplace(id, source.file(id)).first->second;
        };
        I.WM1 = I.s16s(I.wfile(0x3AE));
        I.WM2 = I.s16s(I.wfile(0x3AF));
        I.wrec = I.wfile(WM_MOVE_RECS);
        I.WM_NAMES = I.names_of(I.read_wm_file, { 0x95, 0x96, 0x97 }, 0x94);
        I.NM2 = I.s16s((*I.N)(0x1F1));
        I.nrec = (*I.N)(NM_MOVE_RECS);
        I.index_target_animations(*I.N);
        Bytes van = make_image("van_sel", data / "loadmaps", roms);
        put_be32(van.data() + 0x5EFC, 0x27BDFFE0);
        put_be32(van.data() + 0x5F00, 0xAFB00010);
        I.EV = std::make_unique<Emu>(van, true);
        I.anims_init();
        I.tail_of.clear();     // keep the source pose byte when the only target match omits it
        I.record_map();
        source_steps = I.steps_of(I.derived_table(source.bytes()));
        target_steps = I.steps_of(I.derived_table(I.N->rom()));
        for (const auto& wrestler : source.roster())
            if (installable(source.role(wrestler))) stable_ids.emplace(wrestler.id, source.id(wrestler));
    }
};

WmHackMoveConverter::WmHackMoveConverter(Roms& roms, const fs::path& data, const WmHackRom& source)
    : state_(std::make_unique<State>(roms, data, source)) {}

WmHackMoveConverter::~WmHackMoveConverter() = default;

SaturdayNightMoves WmHackMoveConverter::convert(const WmRecord& wrestler, unsigned fixes) {
    auto& I = state_->index;
    const auto* target = I.N;
    const auto& source = state_->source;
    const bool saturday = std::string_view(source.game()) == SATURDAY_NIGHT_GAME;
    const bool ecw = std::string_view(source.game()) == ECW_HOUSE_PARTY_GAME;
    const bool hulkamania = std::string_view(source.game()) == HULKAMANIA_BETA2_GAME;
    // (2026-12-24, importer 3.0) The universal moveset & taunt rules; Monday Night Raw only after real-ROM verification.
    const bool v3 = (fixes & WM_HACK_MOVESET_V3) && (saturday || ecw || hulkamania);
    const bool native_taunts = hulkamania ? !(fixes & WM_HACK_LEGACY_TAUNTS) : v3;

    Emu original(state_->source_ram, true);
    auto [source_slots, source_abilities] = wm_unpack_moves(original, I.wfile(wrestler.moves), I.wfile(wrestler.abilities), 2'000'000);
    if (source_abilities[0] < 0 || source_abilities[0] > 1) fail("%s: unexpected moveset slot layout", source.title());
    if (state_->layout != source_abilities[0]) {
        I.read_target_slots(*I.EV, source_abilities[0]);
        state_->layout = source_abilities[0];
    }
    std::vector<int> abilities(55);
    std::copy_n(source_abilities.begin(), 31, abilities.begin());
    constexpr int ABILITY_PAIRS[][2] = { {39,35}, {40,36}, {42,37}, {43,38}, {44,39}, {45,40}, {46,41},
        {47,42}, {49,44}, {50,45}, {51,46}, {52,47}, {53,48}, {54,49} };
    for (const auto& pair : ABILITY_PAIRS) abilities[pair[0]] = source_abilities[pair[1]];
    const int source_stance = source_abilities[1];
    // The source and Rev 1 derive movement styles 0,2,1,3,4,5 and 0,2,1,4,6
    // respectively from their packed stance choices. Rev 1 cannot select styles 3/5
    // from a wrestler folder's packed abilities. Its choice 4 selects the women's style.
    constexpr std::array MNR_STANCE{0, 1, 2, 0, 3, 0};
    if (ecw) {
        // The verified ECW roster uses source styles 0, 4 and 6. Its style
        // 6 stand file is identical to Rev 1's file for packed choice 4.
        switch (source_stance) {
        case 0: abilities[1] = 0; break;
        case 4: abilities[1] = 3; break;
        case 6: abilities[1] = 4; break;
        default: fail("ECW House Party: unexpected source stance %d", source_stance);
        }
    } else if (!saturday) {
        if (source_stance < 0 || source_stance >= int(MNR_STANCE.size()))
            fail("Monday Night Raw: unexpected stance %d", source_stance);
        abilities[1] = MNR_STANCE[source_stance];
    }
    if (saturday && (fixes & SN_STANCE) && abilities[1] == 4) {
        switch (wrestler.id) {
        case 0x0101: case 0x0109: case 0x0506: case 0x0507: abilities[1] = 0;
        }
    }

    SaturdayNightMoves out;
    out.own_moves = ojson::object();
    ojson slot_rows = ojson::array(), unsupported = ojson::array(), edit_only = ojson::array();
    ojson records = ojson::object();
    std::vector<Slot> packed_slots(292);
    std::vector<ojson> match_ids(292, 0);
    std::array<int, 292> match_bases{};
    std::map<std::string, int> counts;
    const auto present = [](int move) { return move != 0 && move != 0xFFFF; };
    const auto compatible = [&](int from, int to) {
        if (from < 0 || to < 0 || from + 1 >= int(I.WM1.size()) || to + 1 >= int(I.NM1.size())) return false;
        const uint8_t* a = I.wm_rec(from);
        const uint8_t* b = I.nm_rec(to);
        return a && b && a[3] == b[3] && I.nm_shape(to) == I.wm_shape(from) &&
            (I.WM1[from] > 0) == (I.NM1[to] > 0);
    };
    const auto encodable = [&](int move, const std::vector<int>& categories) {
        // The stock packer picks the first category whose signed move range contains the ID.
        // Some of the table's other entries are playable only in the match list.
        int category = categories.front();
        if (move != 0) {
            const int value = sx16(uint16_t(move));
            for (const int candidate : categories) {
                const uint32_t range = 0x800443F8 + 4 * candidate;
                if (value < sx16(I.EV->r16(range)) || value >= sx16(I.EV->r16(range + 2))) continue;
                category = candidate;
                break;
            }
        }
        const auto& values = I.VALS.at(category);
        const auto end = std::find(values.begin(), values.end(), 0xFFFF);
        return std::find(values.begin(), end, move) != end || values.front() == move;
    };
    const auto ranked = [&](int from, const std::vector<int>& options) {
        const auto exact = I.nm_move(from);
        const std::string name = norm(I.get_name(I.WM_NAMES, from - from % 10));
        std::vector<std::pair<std::tuple<int, int, int>, int>> choices;
        for (const int to : options) {
            if (!present(to) || to % 10 != from % 10 || !compatible(from, to)) continue;
            const auto score = std::make_tuple(int(std::find(exact.begin(), exact.end(), to) != exact.end()),
                I.same_steps(from - from % 10, to),
                int(!name.empty() && name == norm(I.get_name(I.NM_NAMES, to - to % 10))));
            choices.emplace_back(score, to);
        }
        std::stable_sort(choices.begin(), choices.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::vector<int> order;
        for (const auto& [score, move] : choices) order.push_back(move);
        return order;
    };
    std::map<std::string, std::string> animation_names;
    bool polishing = false;
    std::map<int, int> taunt_targets;     // (Hulkamania: No Mercy taunt -> the source taunt it plays, per wrestler)
    const auto animation_data = [&](const std::vector<int>& files) {
        ojson names = ojson::array(), metadata = ojson::array();
        for (const int file : files) {
            const int key = I.get(file);
            const auto& [bytes, rec] = I.contents.at(key);
            const auto hash = sha256_hex(*bytes);
            auto [entry, added] = animation_names.try_emplace(hash,
                polishing ? "sn_polish_" + hash.substr(0, 24) + ".bin" : strf("anim_%04zu.bin", out.animations.size()));
            if (added) out.animations.emplace(entry->second, *bytes);
            names.push_back(entry->second);
            metadata.push_back(hex_of(rec));
        }
        return ojson{ { "anims", std::move(names) }, { "records", std::move(metadata) } };
    };
    const auto same_files = [&](const std::vector<int>& files, int nm_file) {
        for (const int file : files) {
            const Bytes* target_file = target->get(nm_file);
            if (!target_file || I.wfile(file) != *target_file || (ecw &&
                (I.wa_rec(file)[0] & 15) != (I.na_rec(nm_file)[0] & 15))) return false;
            ++nm_file;
        }
        return true;
    };
    // (V3) How alike a source move and a stock move move: the mean of taunt_motion_similarity over both roles, 0 .. 100.
    const auto motion_similarity = [&](int move, int on) {
        if (move <= 0 || on <= 0 || move >= int(I.WM1.size()) || on >= int(I.NM1.size()) || I.WM1[move] <= 0 ||
            I.NM1[on] <= 0) return 0;
        const int first = I.WM1[move] + 0x19DB, target_first = I.NM1[on] + 0x3322;
        int total = 0;
        for (int role = 0; role < 2; ++role) {
            const Bytes* other = target->get(target_first + role);
            if (!I.ok(first + role) || !other) return 0;
            total += taunt_motion_similarity(I.wfile(first + role), *other);
        }
        return (total + 1) / 2;
    };
    // (V3) The same test append_move makes for identical_motion: both files, and the continuation block when there is one.
    const auto identical_pair = [&](int move, int on) {
        if (move <= 0 || move + 1 >= int(I.WM1.size()) || on <= 0 || on + 1 >= int(I.NM1.size()) || I.WM1[move] <= 0 ||
            I.NM1[on] <= 0) return false;
        const int first = I.WM1[move] + 0x19DB;
        if (!I.ok(first) || !I.ok(first + 1) || !same_files({first, first + 1}, I.NM1[on] + 0x3322)) return false;
        if (!I.wm_shape(move).first || I.WM1[move + 1] <= 0) return true;
        if (I.NM1[on + 1] <= 0) return false;
        std::vector<int> then;
        for (int j = 0; j < 8; ++j) {
            const int file = I.WM1[move + 1] + 0x19DB + j;
            if (!I.ok(file)) return false;
            then.push_back(file);
        }
        return same_files(then, I.NM1[on + 1] + 0x3322);
    };
    // (V3) Whether append_move (a source move, no native variant) takes a stock move: the earlier builds' carrier is the
    // first one of their order it takes.
    const auto accepts = [&](int move, int on) {
        if (on <= 0 || on == 0xFFFF || !compatible(move, on)) return false;
        if (I.WM1[move] <= 0) return (I.wm_flags(move) & ~MOVE_SLOT_FLAGS) == (I.nm_flags(on) & ~MOVE_SLOT_FLAGS);
        const int first = I.WM1[move] + 0x19DB;
        const bool continues = I.wm_shape(move).first;
        if (continues && (I.WM1[move + 1] > 0) != (I.NM1[on + 1] > 0)) return false;
        std::vector<int> then;
        if (continues && I.WM1[move + 1] > 0)
            for (int j = 0; j < 8; j++) then.push_back(I.WM1[move + 1] + 0x19DB + j);
        if (!I.ok(first) || !I.ok(first + 1) || std::any_of(then.begin(), then.end(), [&](int f) { return !I.ok(f); }))
            return false;
        const bool same = same_files({first, first + 1}, I.NM1[on] + 0x3322) &&
            (then.empty() || same_files(then, I.NM1[on + 1] + 0x3322));
        return same || !continues || !then.empty() ||
            (I.wm_flags(move) & ~MOVE_SLOT_FLAGS) == (I.nm_flags(on) & ~MOVE_SLOT_FLAGS);
    };
    // (V3) How many of the slot's derived steps (continuations, catches) play identical files on a given stock base.
    const auto derived_identical = [&](int from, int dst, int base_on) {
        const auto t = state_->target_steps.find(dst);
        const auto s = state_->source_steps.find(from);
        if (t == state_->target_steps.end() || s == state_->source_steps.end()) return 0;
        int n = 0;
        for (const auto& [entry, count, step] : t->second) {
            if (I.CAN.count(entry) || count > int(s->second.size())) continue;
            const auto& [source_entry, source_count, source_step] = s->second[count - 1];
            const int move = source_slots[from].m + source_count * source_step;
            if (move <= 0 || move >= int(I.WM1.size()) || I.WM1[move] <= 0) continue;
            n += identical_pair(move, base_on + count * step);
        }
        return n;
    };
    // (V3) The order in which stock moves are tried for a source move. The earlier builds took the first legal stock move
    // of the ranking, so a source animation often sat on an unrelated carrier (a sleeper hold on a powerbomb, Saturday
    // Night's taunts on Kurt Angle's) -- the move seen whenever the source animation does not play, and always in Edit
    // Mode -- and an identical stock move later in the ranking was missed. Order now (exact matches protected):
    //   -1  the earlier carrier, when it is identical (an exact match never changes);
    //    0  an identical stock move whose derived steps stay at least as identical (an exact match the ranking missed);
    //    1  the earlier carrier, when some derived step of it is identical (those exact steps never change);
    //    2  the rest whose submission bit is the source move's: a weak stock move (no shared name or technique word,
    //       motion under 70, no more identical derived steps) after the earlier carrier; then the same name, then a
    //       shared technique word (technique_words: "piledriver", "sleeper"); then more identical derived steps; then
    //       the closest motion, the earlier carrier keeping its place unless another is CARRIER_KEEP_MARGIN points
    //       closer; the earlier ranking last;
    //    3  the same for stock moves whose submission bit differs (taken only when nothing else passes).
    // Only the order changes: every candidate still has to pass append_move's record type, continuation, file and flag checks.
    int legacy_carrier = 0;
    const auto closest_first = [&](int from, int dst, int move, const std::vector<int>& order) {
        const std::string name = technique_label(I.get_name(I.WM_NAMES, move - move % 10));
        const auto words = technique_words(I.get_name(I.WM_NAMES, move - move % 10));
        const auto it = std::find_if(order.begin(), order.end(), [&](int on) { return accepts(move, on); });
        const int earlier = legacy_carrier = it == order.end() ? 0 : *it;
        const bool earlier_same = earlier && identical_pair(move, earlier);
        const int earlier_derived = earlier ? derived_identical(from, dst, earlier) : 0;
        std::vector<std::tuple<int, int, int, int, int, int>> keyed;
        for (size_t i = 0; i < order.size(); ++i) {
            const int on = order[i];
            const bool same = identical_pair(move, on);
            const int derived = derived_identical(from, dst, on);
            const std::string target_name = I.get_name(I.NM_NAMES, on - on % 10);
            const auto other = technique_words(target_name);
            const int named = !name.empty() && name != "none" && name == technique_label(target_name) ? 2 :
                std::any_of(words.begin(), words.end(), [&](const std::string& w) { return other.count(w) != 0; }) ? 1 : 0;
            // (motion alone decides only with 10 points to spare over the earlier carrier: a short strike's angles say little)
            const int motion = same ? 100 : motion_similarity(move, on);
            const int score = motion + (on == earlier ? CARRIER_KEEP_MARGIN : 0);
            // (a low-confidence stock move -- no shared name or technique word, motion under 70, no more identical
            // derived steps -- never replaces the earlier carrier: one weak match is not traded for another)
            const bool weak = on != earlier && earlier && !same && !named && motion < 70 && derived <= earlier_derived;
            // (a carrier whose submission bit differs from the source move's comes last: a hold stays on a hold)
            const bool hold_kept = ((I.wm_flags(move) ^ I.nm_flags(on)) & 0x0400) == 0;
            const int group = on == earlier && earlier_same ? -1 : same && derived >= earlier_derived ? 0 :
                on == earlier && earlier_derived > 0 ? 1 : hold_kept ? 2 : 3;
            keyed.emplace_back(group, int(weak), -named, -derived, -score, int(i));
        }
        std::sort(keyed.begin(), keyed.end());
        std::vector<int> sorted;
        for (const auto& [group, weak, named, derived, score, i] : keyed) sorted.push_back(order[i]);
        return sorted;
    };
    enum class NativeFit { source, exact, close, stock_chain };
    const auto append_move = [&](int from, int dst, const Slot& slot, int on, const char* category,
                                 bool native_variant = false, uint32_t native_variant_flags = 0,
                                 NativeFit native = NativeFit::source) {
        const int move = slot.m;
        if (on <= 0 || on == 0xFFFF || (!native_variant && native != NativeFit::stock_chain && !compatible(move, on)))
            return false;
        ojson id = on;
        const char* conversion = "target_engine_move";
        if (I.WM1[move] > 0) {
            const int first = I.WM1[move] + 0x19DB;
            std::vector<int> pair{ first, first + 1 }, then;
            const bool continues = I.wm_shape(move).first;
            if (continues && (I.WM1[move + 1] > 0) != (I.NM1[on + 1] > 0)) return false;
            if (continues && I.WM1[move + 1] > 0) {
                const int start = I.WM1[move + 1] + 0x19DB;
                for (int j = 0; j < 8; j++) then.push_back(start + j);
            }
            if ((native == NativeFit::source && std::any_of(pair.begin(), pair.end(), [&](int f) { return !I.ok(f); })) ||
                std::any_of(then.begin(), then.end(), [&](int f) { return !I.ok(f); })) return false;
            const bool same = native == NativeFit::exact || (native == NativeFit::source &&
                same_files(pair, I.NM1[on] + 0x3322) && (then.empty() || same_files(then, I.NM1[on + 1] + 0x3322)));
            // An explicitly verified native child may use Rev 1's record type.
            // Its motion, continuation and non-slot flags still have to match.
            if (native_variant && (!same || continues || I.nm_shape(on).first ||
                ((I.wm_flags(move) ^ I.nm_flags(on)) & ~MOVE_SLOT_FLAGS) != native_variant_flags)) return false;
            conversion = native == NativeFit::close || native == NativeFit::stock_chain ? "closest_native_motion" :
                (same || native == NativeFit::exact ? "identical_motion" : "source_animation");
            if (!same && native == NativeFit::source) {
                // Aerial splashes can have a continuation record with no continuation animation
                // in either game. Keep that engine path only when its non-slot flags agree.
                if (continues && then.empty() &&
                    (I.wm_flags(move) & ~MOVE_SLOT_FLAGS) != (I.nm_flags(on) & ~MOVE_SLOT_FLAGS)) return false;
                const std::string name = strf("%s_%d_on_%d", saturday ? "saturday_night" : source.game(), move, on);
                if (!out.own_moves.contains(name)) {
                    ojson value = animation_data(pair);
                    value["on"] = on;
                    if (!then.empty()) value["then"] = animation_data(then);
                    out.own_moves[name] = std::move(value);
                }
                id = "own:" + name;
            }
        } else {
            // The engines can store the slot's three flags on the base record as well.
            if ((I.wm_flags(move) & ~MOVE_SLOT_FLAGS) != (I.nm_flags(on) & ~MOVE_SLOT_FLAGS)) return false;
        }
        auto changes = I.records(move, on);
        if (native_variant) std::erase_if(changes, [](const auto& edit) { return edit.first == 3; });
        const auto key = std::to_string(dst);
        if (changes.empty()) records.erase(key);
        else records[key] = rec_json(changes);
        match_ids[dst] = id;
        match_bases[dst] = on;
        counts[std::string(category) + "_" + conversion]++;
        slot_rows.push_back({ { "source_slot", from }, { "source_move", move }, { "target_slot", dst },
            { "target_move", on }, { "special", slot.f4 != 0 }, { "conversion", conversion }, { "category", category } });
        if (!saturday) {
            auto& row = slot_rows.back();
            row["source_name"] = latin1_to_utf8(I.get_name(I.WM_NAMES, move - move % 10));
            row["target_name"] = latin1_to_utf8(I.get_name(I.NM_NAMES, on - on % 10));
            if (native_variant) row["native_record_type"] = I.nm_rec(on)[3];
        }
        if (ecw) {
            auto& row = slot_rows.back();
            row["selection"] = conversion == std::string_view("closest_native_motion") ? "CLOSEST_NATIVE_MATCH" :
                conversion == std::string_view("source_animation") ?
                    (v3 ? "SOURCE_ANIMATION_ON_CARRIER" : "CHARACTER_AUTHENTIC_FALLBACK") : "EXACT_NATIVE_MATCH";
            row["source_record_type"] = I.wm_rec(move)[3];
            row["target_record_type"] = I.nm_rec(on)[3];
            row["source_record_flags"] = I.wm_flags(move);
            row["target_record_flags"] = I.nm_flags(on);
            row["record_overrides"] = changes.size();
        }
        return true;
    };

    const auto actor_only = [](int slot) {
        return slot == 225 || (slot >= 227 && slot <= 230) || slot == 235;
    };
    const auto native_exact = [&](int slot, int from, int on) {
        if (!compatible(from, on) || from % 10 != on % 10 || I.WM1[from] <= 0 ||
            (((I.wm_flags(from) ^ I.nm_flags(on)) & ~MOVE_SLOT_FLAGS) && !(from == 340 && on == 16220))) return false;
        const int first = I.WM1[from] + 0x19DB, target_first = I.NM1[on] + 0x3322;
        if (!I.ok(first) || !same_files({first}, target_first)) return false;
        if (actor_only(slot) && !I.wm_shape(from).first) return true;
        if (!I.ok(first + 1) || !same_files({first + 1}, target_first + 1)) return false;
        if (!I.wm_shape(from).first) return true;
        const int next = I.WM1[from + 1], target_next = I.NM1[on + 1];
        if (next <= 0 || target_next <= 0) return next <= 0 && target_next <= 0;
        std::vector<int> then;
        for (int i = 0; i < 8; ++i) {
            const int file = 0x19DB + next + i;
            if (!I.ok(file)) return false;
            then.push_back(file);
        }
        return same_files(then, 0x3322 + target_next);
    };
    const auto near_native = [&](int slot, int from, int on) {
        if (!compatible(from, on) || from % 10 != on % 10 || I.WM1[from] <= 0 || I.wm_shape(from).first ||
            ((I.wm_flags(from) ^ I.nm_flags(on)) & ~MOVE_SLOT_FLAGS)) return 0;
        const auto name = technique_label(I.get_name(I.WM_NAMES, from - from % 10));
        if (name.empty() || name == "none" || name != technique_label(I.get_name(I.NM_NAMES, on - on % 10))) return 0;
        const int first = I.WM1[from] + 0x19DB, target_first = I.NM1[on] + 0x3322;
        int score = 100;
        for (int role = 0; role < (actor_only(slot) ? 1 : 2); ++role) {
            const int file = first + role;
            const Bytes* other = target->get(target_first + role);
            if (!I.ok(file) || !other || (I.wa_rec(file)[0] & 15) != (I.na_rec(target_first + role)[0] & 15)) return 0;
            score = std::min(score, near_pose_keys(I.wfile(file), *other));
        }
        return score >= 85 ? score : 0;
    };
    const auto stock_packs = [&](int entry, Slot candidate) {
        const auto key = std::tuple{state_->layout, entry, candidate.m, candidate.f2, candidate.f3, candidate.f4};
        auto [it, probe] = state_->slot_roundtrips.try_emplace(key, false);
        if (probe) {
            std::vector<Slot> trial(292);
            trial[entry] = candidate;
            const auto bytes = I.nm_pack(trial, abilities);
            it->second = I.nm_unpack(bytes.data(), bytes.data() + 0xB8).first[entry] == candidate;
        }
        return it->second;
    };

    for (const auto& [dst, categories] : I.LAYOUT) {
        const int from = wm_slot_inv(dst);
        const bool target_only = in_wm_block(dst) && !WM_SLOT_INV.count(dst);
        const Slot source_slot = target_only ? Slot{} : source_slots[from];
        auto options = I.CAN_kind.at(dst);
        std::erase_if(options, [&](int move) { return !encodable(move, categories); });
        Slot& edit = packed_slots[dst];
        if (!present(source_slot.m)) {
            int empty = source_slot.m;
            if (!encodable(empty, categories)) empty = (empty == 0 ? 0xFFFF : 0);
            if (!encodable(empty, categories)) {
                if (options.empty()) fail("Saturday Night: no target options for slot %d", dst);
                empty = options.front();
                edit_only.push_back({ { "slot", dst }, { "target_required_move", empty } });
            }
            edit = { empty, source_slot.f2, source_slot.f3, source_slot.f4 };
            match_ids[dst] = empty;
            continue;
        }
        const auto exact_pack = ranked(source_slot.m, options);
        if (ecw) {
            int runtime_exact = 0;
            for (int on : I.CAN_kind.at(dst)) {
                if (!native_exact(from, source_slot.m, on)) continue;
                Slot choice{on, source_slot.f2, source_slot.f3, source_slot.f4};
                if ((encodable(on, categories) || stock_packs(dst, choice)) &&
                    append_move(from, dst, source_slot, on, "primary", false, 0, NativeFit::exact)) {
                    edit = choice;
                    break;
                }
                if (!runtime_exact) runtime_exact = on;
            }
            if (match_bases[dst]) continue;
            if (runtime_exact && append_move(from, dst, source_slot, runtime_exact, "match_only_primary",
                                            false, 0, NativeFit::exact)) {
                // A native move can be legal at runtime but absent from the
                // packer's signed range. Keep a mechanically compatible editor carrier.
                int carrier = encodable(0, categories) ? 0 : 0xFFFF;
                for (int option : exact_pack) {
                    // Related variants have motion in common, even where their display names differ.
                    if (I.same_steps(source_slot.m - source_slot.m % 10, option) < 2 &&
                        !near_native(from, source_slot.m, option)) continue;
                    carrier = option;
                    break;
                }
                if (!encodable(carrier, categories) && !exact_pack.empty()) carrier = exact_pack.front();
                if (encodable(carrier, categories)) {
                    edit = carrier == 0 || carrier == 0xFFFF ? Slot{carrier, 0, 0, 0} :
                        Slot{carrier, source_slot.f2, source_slot.f3, source_slot.f4};
                    edit_only.push_back({{"slot", dst}, {"match_move", runtime_exact}, {"packed_move", carrier},
                        {"reason", "exact_native_move_not_encodable"}});
                    continue;
                }
                fail("ECW House Party: no editor representation at slot %d", dst);
            }
            // The original Dragonsteiner uses the native motion but leaves
            // the opponent at level 0. Use the stock mat landing and record.
            if ((dst == 128 || dst == 129) && source_slot.m == 3660 && I.in_can(dst, 4060) &&
                ((I.wm_flags(3660) ^ I.nm_flags(4060)) & ~MOVE_SLOT_FLAGS) == 0x04000000u &&
                stock_packs(dst, {4060, source_slot.f2, source_slot.f3, source_slot.f4})) {
                const int file = I.WM1[3660] + 0x19DB, native_file = I.NM1[4060] + 0x3322;
                const auto* partner = target->get(native_file + 1);
                if (I.ok(file) && I.ok(file + 1) && same_files({file}, native_file) && partner &&
                    I.wfile(file + 1) == *partner && (I.wa_rec(file + 1)[0] & 15) == 0 &&
                    (I.na_rec(native_file + 1)[0] & 15) == 1 &&
                    append_move(from, dst, source_slot, 4060, "primary", false, 0, NativeFit::close)) {
                    edit = {4060, source_slot.f2, source_slot.f3, source_slot.f4};
                    slot_rows.back()["reason"] = "identical_motion_with_stock_mat_landing";
                    continue;
                }
            }
            // Francine's corner Bronco Buster uses the same actor/partner
            // choreography for all four phases. Keep Rev 1's corner loop
            // records, since the source and target continuation flags differ.
            if ((dst == 128 || dst == 129) && source_slot.m == 3650 && I.in_can(dst, 4030) &&
                ((I.wm_flags(3650) ^ I.nm_flags(4030)) & ~MOVE_SLOT_FLAGS) == 0 &&
                stock_packs(dst, {4030, source_slot.f2, source_slot.f3, source_slot.f4})) {
                bool same_chain = true;
                for (int i = 0; i < 4; ++i) {
                    const int file = I.WM1[3650 + i] + 0x19DB;
                    same_chain = same_chain && I.wm_rec(3650 + i) && I.nm_rec(4030 + i) &&
                        I.wm_rec(3650 + i)[3] == I.nm_rec(4030 + i)[3] && I.ok(file + 1) &&
                        same_files({file, file + 1}, I.NM1[4030 + i] + 0x3322);
                }
                if (same_chain && append_move(from, dst, source_slot, 4030, "primary", false, 0, NativeFit::stock_chain)) {
                    edit = {4030, source_slot.f2, source_slot.f3, source_slot.f4};
                    slot_rows.back()["reason"] = "identical_four_phase_motion_with_stock_corner_continuation";
                    continue;
                }
            }
            std::vector<std::pair<int, int>> near;
            for (int on : exact_pack)
                if (const int score = near_native(from, source_slot.m, on)) near.emplace_back(-score, on);
            std::sort(near.begin(), near.end());
            for (const auto& [score, on] : near) {
                if (!append_move(from, dst, source_slot, on, "primary", false, 0, NativeFit::close)) continue;
                edit = {on, source_slot.f2, source_slot.f3, source_slot.f4};
                auto& row = slot_rows.back();
                row["pose_key_similarity_percent"] = -score;
                row["alternatives"] = ojson::array();
                for (const auto& [other_score, other] : near)
                    if (on != other) row["alternatives"].push_back({{"target_move", other}, {"score", -other_score}});
                break;
            }
            if (match_bases[dst]) continue;
        }
        // Hulkamania 64's in-match and winning taunts (2026-12-22, wrestler accuracy overhaul): No Mercy's own animations,
        // never a source animation laid on a stock carrier. The source-animation path put 272 of the roster's taunt rows
        // on one carrier (14160, Kurt Angle's taunt), the taunt the user saw over and over in game. Order: the identical
        // No Mercy taunt; else the closest one by motion (taunt_motion_similarity), a different one for each source
        // taunt of his; only when no compatible No Mercy taunt exists, the old path below.
        // (V3, 2026-12-24) The same order for Saturday Night and ECW House Party. There a closest taunt below
        // TAUNT_FLOOR is not taken: the source animation stays, on the closest carrier, and the row asks for review.
        // Hulkamania keeps the 2.0 choice the user accepted in game.
        int below_floor = 0, below_floor_move = 0;
        if (native_taunts && from == dst && dst >= 227 && dst <= 235) {
            for (const int on : I.CAN_kind.at(dst)) {
                if (!native_exact(from, source_slot.m, on)) continue;
                const Slot choice{on, source_slot.f2, source_slot.f3, source_slot.f4};
                if (!encodable(on, categories) && !stock_packs(dst, choice)) continue;
                if (!append_move(from, dst, source_slot, on, "primary", false, 0, NativeFit::exact)) continue;
                edit = choice;
                slot_rows.back()["selection"] = "EXACT_NATIVE_MATCH";
                break;
            }
            if (!match_bases[dst] && I.WM1[source_slot.m] > 0 && I.ok(I.WM1[source_slot.m] + 0x19DB)) {
                const Bytes source_motion = I.wfile(I.WM1[source_slot.m] + 0x19DB);
                std::vector<std::pair<int, int>> near;
                for (const int on : I.CAN_kind.at(dst)) {
                    if (!present(on) || on % 10 != source_slot.m % 10 || !compatible(source_slot.m, on) || I.NM1[on] <= 0 ||
                        ((I.wm_flags(source_slot.m) ^ I.nm_flags(on)) & ~MOVE_SLOT_FLAGS)) continue;
                    const Slot choice{on, source_slot.f2, source_slot.f3, source_slot.f4};
                    if (!encodable(on, categories) && !stock_packs(dst, choice)) continue;
                    const Bytes* motion = target->get(I.NM1[on] + 0x3322);
                    const int score = motion ? taunt_motion_similarity(source_motion, *motion) : 0;
                    if (score > 0) near.emplace_back(score, on);
                }
                std::stable_sort(near.begin(), near.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
                // (one No Mercy taunt per source taunt: a second source taunt of his never lands on a taunt already used)
                const auto taken = [&](int on) {
                    const auto it = taunt_targets.find(on);
                    return it != taunt_targets.end() && it->second != source_slot.m;
                };
                std::stable_partition(near.begin(), near.end(), [&](const auto& x) { return !taken(x.second); });
                for (const auto& [score, on] : near) {
                    if (!hulkamania && score < TAUNT_FLOOR) {
                        if (score > below_floor) below_floor = score, below_floor_move = on;
                        continue;
                    }
                    if (!append_move(from, dst, source_slot, on, "primary", false, 0, NativeFit::close)) continue;
                    edit = {on, source_slot.f2, source_slot.f3, source_slot.f4};
                    auto& row = slot_rows.back();
                    row["selection"] = "CLOSEST_NATIVE_MATCH";
                    row["motion_similarity_percent"] = score;
                    row["alternatives"] = ojson::array();
                    for (const auto& [other_score, other] : near)
                        if (other != on && row["alternatives"].size() < 3)
                            row["alternatives"].push_back({{"target_move", other}, {"score", other_score},
                                {"target_name", latin1_to_utf8(I.get_name(I.NM_NAMES, other - other % 10))}});
                    if (taken(on)) row["reason"] = "every compatible No Mercy taunt is already used by another of his taunts";
                    break;
                }
            }
            if (match_bases[dst]) {
                taunt_targets.try_emplace(match_bases[dst], source_slot.m);
                continue;
            }
        }
        const bool closest_carrier = v3 && !(dst >= 224 && dst <= 226);   // (entrance carriers: unchanged, see the reports)
        const auto note_carrier = [&]() {
            if (!closest_carrier || slot_rows.empty() || slot_rows.back()["target_slot"] != dst ||
                slot_rows.back()["conversion"] != "source_animation") return;
            auto& row = slot_rows.back();
            row["carrier_choice"] = "closest_compatible_motion";
            if (legacy_carrier && legacy_carrier != match_bases[dst]) {
                row["earlier_carrier"] = legacy_carrier;
                row["earlier_carrier_similarity_percent"] = motion_similarity(source_slot.m, legacy_carrier);
            }
            row["carrier_similarity_percent"] = motion_similarity(source_slot.m, match_bases[dst]);
            row["carrier_submission_bit_matches_source"] = ((I.wm_flags(source_slot.m) ^ I.nm_flags(match_bases[dst])) & 0x0400) == 0;
            {
                const std::string source_name = I.get_name(I.WM_NAMES, source_slot.m - source_slot.m % 10);
                const std::string carrier_name = I.get_name(I.NM_NAMES, match_bases[dst] - match_bases[dst] % 10);
                const auto a = technique_words(source_name), b = technique_words(carrier_name);
                const std::string label = technique_label(source_name);
                row["carrier_confidence"] = !label.empty() && label != "none" && label == technique_label(carrier_name) ? "same_name" :
                    std::any_of(a.begin(), a.end(), [&](const std::string& w) { return b.count(w) != 0; }) ? "same_technique_word" :
                    row["carrier_similarity_percent"].get<int>() >= 70 ? "close_motion" : "low";
            }
            if (below_floor) {
                row["review"] = "closest_native_taunt_below_confidence_floor";
                row["closest_native_taunt"] = {{"target_move", below_floor_move}, {"score", below_floor},
                    {"target_name", latin1_to_utf8(I.get_name(I.NM_NAMES, below_floor_move - below_floor_move % 10))}};
            }
        };
        for (const int on : closest_carrier ? closest_first(from, dst, source_slot.m, exact_pack) : exact_pack)
            if (append_move(from, dst, source_slot, on, "primary")) { edit = { on, source_slot.f2, source_slot.f3, source_slot.f4 }; break; }
        if (match_bases[dst]) { note_carrier(); continue; }

        auto match_options = I.CAN_kind.at(dst);
        std::erase_if(match_options, [&](int move) { return encodable(move, categories); });
        const auto match_order = ranked(source_slot.m, match_options);
        for (const int on : closest_carrier ? closest_first(from, dst, source_slot.m, match_order) : match_order)
            if (append_move(from, dst, source_slot, on, "match_only_primary")) break;
        note_carrier();

        int empty = encodable(0, categories) ? 0 : 0xFFFF;
        if (!encodable(empty, categories)) {
                if (options.empty() || (saturday && !match_bases[dst] && source_slot.f4))
                fail("Saturday Night: no safe representation for move %d in slot %d", source_slot.m, from);
            empty = exact_pack.empty() ? options.front() : exact_pack.front();
            counts["required_stock_engine_defaults"]++;
        }
        edit = { empty, 0, 0, 0 };
        if (match_bases[dst]) {
            edit_only.push_back({ { "slot", dst }, { "match_move", match_bases[dst] }, { "packed_move", empty },
                { "reason", "stock_packer_does_not_encode_this_match_move" } });
            continue;
        }
        match_ids[dst] = empty;
        unsupported.push_back({ { "source_slot", from }, { "source_move", source_slot.m }, { "target_slot", dst },
            { "source_name", latin1_to_utf8(I.get_name(I.WM_NAMES, source_slot.m - source_slot.m % 10)) },
            { "source_special", source_slot.f4 != 0 }, { "target_move", empty },
            { "reason", present(empty) ? "target_slot_requires_stock_engine_default" : "no_compatible_source_motion" } });
        // (V3) An empty taunt or entrance slot: the closest No Mercy taunts of the slot's kind by motion, the record type
        // not required. Reported for review only; the slot stays as the source data allows (empty).
        const bool source_motion_known = source_slot.m < int(I.WM1.size()) && I.WM1[source_slot.m] > 0 &&
            I.ok(I.WM1[source_slot.m] + 0x19DB);
        if (v3 && dst >= 224 && dst <= 235) unsupported.back()["source_animation_available"] = source_motion_known;
        if (v3 && dst >= 224 && dst <= 235 && source_motion_known) {
            const Bytes source_motion = I.wfile(I.WM1[source_slot.m] + 0x19DB);
            std::vector<std::pair<int, int>> near;
            for (const int on : I.CAN_kind.at(dst)) {
                if (!present(on) || on % 10 != source_slot.m % 10 || on >= int(I.NM1.size()) || I.NM1[on] <= 0) continue;
                const Bytes* motion = target->get(I.NM1[on] + 0x3322);
                if (const int score = motion ? taunt_motion_similarity(source_motion, *motion) : 0) near.emplace_back(score, on);
            }
            std::stable_sort(near.begin(), near.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
            ojson candidates = ojson::array();
            for (const auto& [score, on] : near) {
                if (candidates.size() == 3) break;
                candidates.push_back({{"target_move", on}, {"score", score},
                    {"target_name", latin1_to_utf8(I.get_name(I.NM_NAMES, on - on % 10))},
                    {"same_record_type", I.wm_rec(source_slot.m) && I.nm_rec(on) && I.wm_rec(source_slot.m)[3] == I.nm_rec(on)[3]},
                    {"applied", false}});
            }
            unsupported.back()["review_candidates"] = std::move(candidates);
        }
    }
    for (int from = 0; from < 292; from++) {
        const auto& slot = source_slots[from];
        if (!present(slot.m)) continue;
        if ((in_wm_block(from) && !WM_SLOT.count(from)) || !I.CAN.count(wm_slot(from)))
            unsupported.push_back({ { "source_slot", from }, { "source_move", slot.m },
                { "source_name", latin1_to_utf8(I.get_name(I.WM_NAMES, slot.m - slot.m % 10)) },
                { "source_special", slot.f4 != 0 },
                { "reason", "no_equivalent_slot_in_stock_packing_layout" } });
    }

    // The match creates variants from the selected base entries. Overlay the source's corresponding variants.
    const auto& source_steps = state_->source_steps;
    for (const auto& [dst, variants] : state_->target_steps) {
        if (!I.CAN.count(dst) || !match_bases[dst]) continue;
        const int from = wm_slot_inv(dst);
        if (!present(source_slots[from].m)) continue;
        const auto available = source_steps.find(from);
        if (available == source_steps.end()) continue;
        for (const auto& [entry, count, step] : variants) {
            if (I.CAN.count(entry) || count > int(available->second.size())) continue;
            const auto& [source_entry, source_count, source_step] = available->second[count - 1];
            const int move = source_slots[from].m + source_count * source_step;
            if (move <= 0 || move >= int(I.WM1.size()) || I.WM1[move] <= 0) continue;
            const int on = match_bases[dst] + count * step;
            const Slot variant{ move, 0, 0, 0 };
            // These two reversal pairs use the stock type 0 instead of WM's
            // type 80. append_move still requires both files and all non-slot flags.
            if ((ecw || v3) && ((move == 342 && on == 16222) || (move == 622 && on == 552)) &&
                I.wm_rec(move) && I.nm_rec(on) && I.wm_rec(move)[3] == 80 && I.nm_rec(on)[3] == 0 &&
                append_move(source_entry, entry, variant, on, "derived", true)) continue;
            if (append_move(source_entry, entry, variant, on, "derived")) continue;
            std::vector<int> alternatives;
            for (const int base : I.CAN_kind.at(dst)) alternatives.push_back(base + count * step);
            for (const int other : ranked(move, alternatives))
                if (append_move(source_entry, entry, variant, other, "derived")) break;
            if (match_bases[entry]) continue;
            unsupported.push_back({ { "source_slot", source_entry }, { "source_move", move }, { "target_slot", entry },
                { "reason", "derived_variant_needs_a_compatible_record" } });
        }
    }
    // Apply corrections after the baseline is built. Unrelated move names,
    // animation files, and report rows keep their original identities.
    polishing = saturday;
    ojson fixes_report = ojson::array();
    const auto legal = [&](int slot, int move) {
        if (!I.in_can(slot, move)) return false;
        auto trial = packed_slots;
        trial[slot].m = move;
        const auto bytes = I.nm_pack(trial, abilities);
        const auto unpacked = I.nm_unpack(bytes.data(), bytes.data() + 0xB8);
        return std::all_of(I.LAYOUT.begin(), I.LAYOUT.end(), [&](const auto& row) {
            return unpacked.first[row.first] == trial[row.first];
        });
    };
    const auto step_is = [](const auto& table, int base, int child) {
        const auto it = table.find(base);
        return it != table.end() && !it->second.empty() && it->second.front() == std::array{child, 1, 2};
    };
    const auto drop_row = [&](int slot) {
        for (auto it = slot_rows.begin(); it != slot_rows.end(); ++it) {
            if (it->at("target_slot") != slot) continue;
            const auto key = it->at("category").get<std::string>() + "_" + it->at("conversion").get<std::string>();
            if (--counts.at(key) == 0) counts.erase(key);
            slot_rows.erase(it);
            return;
        }
    };
    const auto drop_missing = [&](int slot) {
        for (auto it = unsupported.begin(); it != unsupported.end(); ++it) {
            if (it->at("source_slot") != slot) continue;
            unsupported.erase(it);
            return;
        }
    };
    bool whip_special = false;
    // Rev 1's special dispatcher tests the availability bit supplied by
    // slot 0x5E and catches with its +1 variant. Slots 90/91 are the
    // ordinary strong whip grapple and stay assigned to Back Toss.
    if (saturday && (fixes & SN_SIGNATURE_MOVES) && wrestler.id == 0x0301 && source_slots[102] == Slot{3280, 0, 0, 1} &&
        !packed_slots[94].m && !match_bases[94] && !match_bases[95] && legal(94, 3390) &&
        step_is(source_steps, 102, 103) && step_is(state_->target_steps, 94, 95) &&
        compatible(3280, 3390) && compatible(3282, 3392)) {
        if (!append_move(102, 94, source_slots[102], 3390, "primary") ||
            !append_move(103, 95, {3282, 0, 0, 0}, 3392, "derived"))
            fail("Saturday Night: the verified Spinebuster pair is incomplete");
        packed_slots[94] = {3390, 0, 0, 1};
        drop_missing(102);
        fixes_report.push_back({ { "change", "spinebuster" }, { "source_slots", {102,103} },
            { "target_slots", {94,95} }, { "target_moves", {3390,3392} }, { "stock_special_dispatch_bit", 4 } });
        whip_special = true;
    }
    if (!saturday && source_slots[102].f4 && present(source_slots[102].m) &&
        !present(packed_slots[94].m) && !match_bases[94] && !match_bases[95] &&
        step_is(source_steps, 102, 103) && step_is(state_->target_steps, 94, 95)) {
        const Slot base = source_slots[102];
        const Slot variant{base.m + 2, 0, 0, 0};
        auto choices = ranked(base.m, I.CAN_kind.at(94));
        if (ecw) std::stable_partition(choices.begin(), choices.end(), [&](int carrier) {
            return native_exact(102, base.m, carrier) && native_exact(103, variant.m, carrier + 2);
        });
        for (const int carrier : choices) {
            // Raw's 3352 uses type 100. The stock 3510/3512 whip-special pair
            // provides both exact motions. Its catch uses the stock type 0.
            const bool native_child = base.m == 3350 && carrier == 3510 && I.wm_rec(3352) && I.nm_rec(3512) &&
                I.wm_rec(3352)[3] == 100 && I.nm_rec(3512)[3] == 0 &&
                same_files({I.WM1[3350] + 0x19DB, I.WM1[3350] + 0x19DC}, I.NM1[3510] + 0x3322);
            // Rev 1's Boss Man catch keeps the native type and flag 0x04000000.
            // Both catch animations must match; the opening stays on the source pair.
            const bool bossman = !ecw && (fixes & WM_HACK_POLISH_V2) && base.m == 3330 && carrier == 3460 &&
                I.wm_rec(3332) && I.nm_rec(3462) && I.wm_rec(3332)[3] == 100 && I.nm_rec(3462)[3] == 0;
            if (!legal(94, carrier) || !append_move(103, 95, variant, carrier + 2, "derived",
                native_child || bossman, bossman ? 0x04000000u : 0)) continue;
            if (!append_move(102, 94, base, carrier, "primary")) {
                drop_row(95);
                match_ids[95] = 0;
                match_bases[95] = 0;
                records.erase("95");
                continue;
            }
            packed_slots[94] = {carrier, base.f2, base.f3, base.f4};
            drop_missing(102);
            fixes_report.push_back({ { "change", "irish_whip_special" }, { "source_slots", {102,103} },
                { "target_slots", {94,95} }, { "target_moves", {carrier,carrier + 2} }, { "stock_special_dispatch_bit", 4 } });
            if (bossman) fixes_report.back()["native_catch"] = {
                {"source_type", 100}, {"target_type", 0}, {"flag_difference", 0x04000000u}, {"pair_identical", true}};
            whip_special = true;
            break;
        }
    }
    // (V3 may have given slot 35's source animation a closer carrier than 340; the verified native pair is the same.)
    if (saturday && (fixes & SN_SIGNATURE_MOVES) && wrestler.id == 0x0201 && source_slots[35].m == 340 &&
        (match_bases[35] == 340 || (v3 && match_bases[35] && match_bases[35] != 16220)) && !match_bases[36] &&
        legal(35, 16220) &&
        step_is(source_steps, 35, 36) && step_is(state_->target_steps, 35, 36) &&
        I.wm_rec(342) && I.wm_rec(342)[3] == 80 && I.nm_rec(16222) && I.nm_rec(16222)[3] == 0 &&
        compatible(340, 16220) && same_files({I.WM1[340] + 0x19DB, I.WM1[340] + 0x19DC}, I.NM1[16220] + 0x3322)) {
        // Slot 36's native arm-screw record has the same animation, role and
        // no next step. Keep the target record type rather than installing 80.
        if (append_move(36, 36, {342, 0, 0, 0}, 16222, "derived", true)) {
            drop_row(35);
            if (!append_move(35, 35, source_slots[35], 16220, "primary"))
                fail("Saturday Night: the verified Arm Dragon Screw parent is incomplete");
            packed_slots[35].m = 16220;
            drop_missing(36);
            fixes_report.push_back({ { "change", "arm_dragon_screw" }, { "source_slots", {35,36} },
                { "target_slots", {35,36} }, { "target_moves", {16220,16222} },
                { "source_variant_type", 80 }, { "native_variant_type", 0 } });
        }
    }
    ojson editor_fixes = ojson::array();
    if (saturday && (fixes & WM_HACK_POLISH_V2) && wrestler.id == 0x0101) {
        for (const int slot : {70, 72}) {
            // Only the stock Edit Mode representation changes. The match keeps
            // Sid's original Jackknife on its existing source animation pair.
            // (V3 may give the source animation a closer carrier than 1280; the Edit Mode choice is the same.)
            const int carrier = packed_slots[slot].m;
            if (source_slots[slot].m != 1780 || (carrier != 1280 && !v3) || carrier == 1570 ||
                match_ids[slot] != strf("own:saturday_night_1780_on_%d", carrier) || !legal(slot, 1570)) continue;
            packed_slots[slot].m = 1570;
            editor_fixes.push_back({{"slot", slot}, {"old", carrier}, {"new", 1570}});
        }
    }
    if (saturday && (fixes & WM_HACK_POLISH_V2) && wrestler.id == 0x0902) {
        // Cactus Jack's solo gesture has the same actor frames in the ROMs.
        // Match playback keeps the source record, sound cues and both files.
        for (const int slot : {228, 235}) {
            if (source_slots[slot] != Slot{11810, 0, 0, 0} || packed_slots[slot].m != 14160 ||
                match_ids[slot] != "own:saturday_night_11810_on_14160" || !compatible(11810, 14240) ||
                I.nm_flags(14240) != I.nm_flags(14160) ||
                !same_files({I.WM1[11810] + 0x19DB}, I.NM1[14240] + 0x3322) || !legal(slot, 14240)) continue;
            packed_slots[slot].m = 14240;
            editor_fixes.push_back({{"slot", slot}, {"old", 14160}, {"new", 14240}, {"same_actor_frames", true}});
        }
    }
    const auto cpu_slot = [&](int preferred) {
        if (preferred <= 0 || preferred >= 292) return 0;
        for (const auto& row : slot_rows) {
            if (row["source_slot"] != preferred || row["category"] == "derived") continue;
            const int dest = row["target_slot"];
            if (dest > 0 && dest < 292 && present(match_bases[dest])) return dest;
        }
        return 0;
    };
    const int secondary = source_abilities[43];
    const bool cpu_fix = !saturday || (fixes & SN_CPU) != 0;
    const int source_cpu_target = cpu_fix ? cpu_slot(secondary) : 0;
    if (cpu_fix) abilities[48] = source_cpu_target;
    if (!saturday) abilities[45] = cpu_slot(source_abilities[40]);
    const bool typhoon_avalanche = !saturday && !ecw && (fixes & WM_HACK_ENHANCED) && wrestler.id == 0x0902 &&
        secondary == 262 && !abilities[48] && source_slots[196].m == 6350 && source_slots[196].f4 &&
        match_bases[196] == 6870 && packed_slots[196].m == 6870 &&
        match_ids[196] == "own:monday_night_raw_1_1_6350_on_6870";
    if (typhoon_avalanche) abilities[48] = 196;
    const Bytes packed = I.nm_pack(packed_slots, abilities);
    const auto [roundtrip_slots, roundtrip_abilities] = I.nm_unpack(packed.data(), packed.data() + 0xB8);
    if (roundtrip_abilities[0] != abilities[0]) fail("Saturday Night: target moveset changed the slot layout");
    if ((abilities[1] != source_abilities[1] && roundtrip_abilities[1] != abilities[1]) ||
        (cpu_fix && roundtrip_abilities[48] != abilities[48]) ||
        (!saturday && roundtrip_abilities[45] != abilities[45]))
        fail("Saturday Night: target packer rejected a corrected ability");
    for (const auto& [slot, categories] : I.LAYOUT)
        if (!(roundtrip_slots[slot] == packed_slots[slot]))
            fail("Saturday Night: target pack/unpack changes slot %d (move %d -> %d, flags %d%d%d -> %d%d%d)", slot,
                packed_slots[slot].m, roundtrip_slots[slot].m, packed_slots[slot].f2, packed_slots[slot].f3,
                packed_slots[slot].f4, roundtrip_slots[slot].f2, roundtrip_slots[slot].f3, roundtrip_slots[slot].f4);
    ojson normalized = ojson::array();
    for (int j = 0; j < 55; j++)
        if (roundtrip_abilities[j] != abilities[j])
            normalized.push_back({ { "target_field", j }, { "requested", abilities[j] }, { "unpacked", roundtrip_abilities[j] } });
    out.packed_hex = hex_of(packed);
    ojson slots = ojson::array();
    for (int j = 0; j < 292; j++) {
        Slot flags = packed_slots[j];
        if (match_bases[j] && I.CAN.count(j)) flags = source_slots[whip_special && j == 94 ? 102 : wm_slot_inv(j)];
        slots.push_back(ojson::array({ match_ids[j], flags.f2, flags.f3, flags.f4 }));
    }
    ojson unmapped_values = ojson::array();
    std::vector<int> unmapped_fields{31, 32, 33, 34};
    if (!saturday && source_abilities[40] && !abilities[45]) unmapped_fields.push_back(40);
    if (!cpu_fix || (secondary && !source_cpu_target)) unmapped_fields.push_back(43);
    for (const int field : unmapped_fields)
        if (source_abilities[field]) unmapped_values.push_back({ { "source_field", field }, { "value", source_abilities[field] } });
    out.slots = { { "slots", slots }, { "records", records } };
    out.report = { { "counts", counts }, { "slots", slot_rows }, { "unconverted", unsupported },
        { "target_required_defaults", edit_only }, { "packed_slot_roundtrip", true },
        { "target_roundtrip_adjustments", normalized }, { "unmapped_source_ability_fields", unmapped_fields },
        { "unmapped_nonzero_source_abilities", unmapped_values },
        { "edit_mode_uses_stock_carriers_for_source_animations", true } };
    out.review = { { "schema", 1 }, { "moves", fixes_report },
        { "stance", { { "source", source_abilities[1] }, { "target", roundtrip_abilities[1] } } },
        { "entry", { { "source", source_abilities[8] }, { "target", roundtrip_abilities[8] } } },
        { "cpu_secondary", { { "source_slot", secondary }, { "target_slot", roundtrip_abilities[48] },
            { "primary_preserved", roundtrip_abilities[45] } } },
        { "relations", saturday_night_relations(source_abilities, state_->stable_ids) } };
    std::set<int> mapped_derived, reported_derived;
    ojson taunts = ojson::array();
    for (const auto& row : slot_rows) {
        const int from = row["source_slot"];
        if (row["category"] == "derived") mapped_derived.insert(from);
        if (from >= 224 && from <= 235) taunts.push_back(row);
    }
    for (const auto& row : unsupported) {
        const auto reason = row["reason"].get<std::string>();
        if (reason.starts_with("derived_")) reported_derived.insert(row["source_slot"].get<int>());
    }
    unsigned other_derived = 0;
    for (const auto& [parent, variants] : source_steps) {
        if (!present(source_slots[parent].m)) continue;
        for (const auto& [slot, count, step] : variants) {
            const int move = source_slots[parent].m + count * step;
            if (move <= 0 || move >= int(I.WM1.size()) || I.WM1[move] <= 0) continue;
            if (!mapped_derived.contains(slot) && !reported_derived.contains(slot)) ++other_derived;
        }
    }
    out.review["reported_missing_derived"] = reported_derived.size();
    out.review["additional_missing_derived"] = other_derived;
    out.review["entry_and_taunt_slots"] = taunts;
    if (!editor_fixes.empty()) out.review["edit_mode_carriers"] = std::move(editor_fixes);
    if (typhoon_avalanche) out.review["enhanced_cpu"] = {{"field", 48}, {"original", 0}, {"enhanced", 196}};
    if (saturday && fixes) out.report["polish"] = out.review;
    if (!saturday) {
        constexpr std::array SOURCE_STYLE{0, 2, 1, 3, 4, 5};
        constexpr std::array TARGET_STYLE{0, 2, 1, 4, 6};
        const int source_style = ecw ? source_stance : SOURCE_STYLE.at(source_stance);
        const int target_style = TARGET_STYLE.at(roundtrip_abilities[1]);
        out.review["stance"]["source_movement_style"] = source_style;
        out.review["stance"]["target_movement_style"] = target_style;
        out.review["stance"]["status"] = source_style == target_style ? "same_movement_style" : "stock_default_unrepresentable_style";
        out.review["cpu_primary"] = { { "source_slot", source_abilities[40] }, { "target_slot", roundtrip_abilities[45] } };
        out.review["source_ability_field_count"] = source_abilities.size();
        out.review["target_ability_field_count"] = roundtrip_abilities.size();
        out.report["occupied_source_slots"] = std::count_if(source_slots.begin(), source_slots.end(),
            [&](const Slot& slot) { return present(slot.m); });
        out.report["source_special_slots"] = std::count_if(source_slots.begin(), source_slots.end(),
            [&](const Slot& slot) { return present(slot.m) && slot.f4; });
        out.report["review"] = out.review;
    }
    if (ecw) {
        for (auto& missing : out.report["unconverted"])
            missing["selection"] = "UNRESOLVED_NO_SAFE_MATCH";
        out.report["native_compatibility_source"] = "normalized No Mercy USA Rev 1 records and both ROM packing layouts";
    }
    return out;
}

namespace {
Bytes saturday_night_packed_bytes(std::string_view text) {
    if (text.size() != 0xD8 * 2) fail("Saturday Night: invalid packed moveset length");
    const auto hex = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        fail("Saturday Night: packed moveset contains a non-hex digit");
    };
    Bytes bytes(0xD8);
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = uint8_t(hex(text[2*i]) * 16 + hex(text[2*i+1]));
    return bytes;
}
}

ojson WmHackMoveConverter::taunt_calibration() {
    auto& I = state_->index;
    const auto* target = I.N;
    std::set<int> files;
    for (int layout = 0; layout < 2; ++layout) {
        I.read_target_slots(*I.EV, layout);
        for (int slot = 227; slot <= 235; ++slot) {
            if (!I.CAN_kind.count(slot)) continue;
            for (const int move : I.CAN_kind.at(slot))
                if (move > 0 && move < int(I.NM1.size()) && I.NM1[move] > 0) files.insert(I.NM1[move] + 0x3322);
        }
    }
    I.read_target_slots(*I.EV, state_->layout < 0 ? 0 : state_->layout);
    std::vector<const Bytes*> motions;
    for (const int file : files)
        if (const Bytes* motion = target->get(file)) motions.push_back(motion);
    std::vector<long> histogram(101);
    long identical = 0;
    for (size_t a = 0; a < motions.size(); ++a)
        for (size_t b = a + 1; b < motions.size(); ++b) {
            if (*motions[a] == *motions[b]) { ++identical; continue; }
            ++histogram[std::clamp(taunt_motion_similarity(*motions[a], *motions[b]), 0, 100)];
        }
    return { { "taunt_files", motions.size() }, { "identical_pairs_skipped", identical }, { "histogram", histogram } };
}

ojson WmHackMoveConverter::move_index() {
    auto& I = state_->index;
    const auto* target = I.N;
    ojson slots = ojson::object();
    for (int layout = 0; layout < 2; ++layout) {
        I.read_target_slots(*I.EV, layout);
        for (const auto& [slot, categories] : I.LAYOUT)
            for (const int move : I.CAN_kind.at(slot)) {
                auto& row = slots[std::to_string(move)];
                if (row.is_null()) row = ojson::array({ ojson::array(), ojson::array() });
                row[layout].push_back(slot);
            }
    }
    I.read_target_slots(*I.EV, state_->layout < 0 ? 0 : state_->layout);
    ojson moves = ojson::array();
    for (int m = 1; m < int(I.NM2.size()); ++m) {
        const uint8_t* rec = I.nm_rec(m);
        if (!rec) continue;
        const uint32_t flags = I.nm_flags(m);
        ojson row = { { "move", m }, { "base", m - m % 10 },
            { "name", latin1_to_utf8(I.get_name(I.NM_NAMES, m - m % 10)) },
            { "record_type", rec[3] }, { "flags", flags },
            { "damage_bytes", ojson::array({ rec[6], rec[7], rec[8] }) },
            { "record_hex", hex_of(Bytes(rec, rec + 36)) },
            { "special_mark", (flags & 0x8000u) != 0 },          // (movex.c: "the special, as the game marks it")
            { "submission", (flags & 0x0400u) != 0 },            // (movex.c qa_fsub: "its record's 0x0400")
            { "continues", (flags & 0x1E00u) != 0 },             // (movex.c: a continuation entry, flags & 0x1E00)
            { "slot_flags", flags & MOVE_SLOT_FLAGS } };
        if (m < int(I.NM1.size()) && I.NM1[m] > 0) {
            const int file = I.NM1[m] + 0x3322;
            ojson anims = ojson::array();
            for (int role = 0; role < 2; ++role) {
                const Bytes* b = target->get(file + role);
                if (!b || b->size() < 4 || file + role < int(NM_ANIM0) || file + role >= int(NM_ANIM0 + NM_ANIM_N)) continue;
                const uint16_t head = uint16_t((*b)[0] << 8 | (*b)[1]);
                anims.push_back({ { "file", file + role }, { "role", role ? "defender" : "attacker" },
                    { "frames", int((*b)[2] << 8 | (*b)[3]) }, { "end_pose_kind", head >> 10 },
                    { "end_level", I.na_rec(file + role)[0] & 15 }, { "sha256", sha256_hex(*b).substr(0, 16) } });
            }
            row["animations"] = std::move(anims);
        }
        if (const auto it = slots.find(std::to_string(m)); it != slots.end()) row["slots_by_layout"] = *it;
        moves.push_back(std::move(row));
    }
    ojson source_names = ojson::object();
    for (const auto& [base, name] : I.WM_NAMES) source_names[std::to_string(base)] = latin1_to_utf8(name);
    return { { "schema", 1 }, { "target", "WWF No Mercy USA Rev 1" }, { "source", state_->source.title() },
        { "moves", std::move(moves) }, { "source_move_names", std::move(source_names) } };
}

MovesetUnpacked WmHackMoveConverter::unpack(std::string_view hex) {
    const auto bytes = saturday_night_packed_bytes(hex);
    return state_->index.nm_unpack(bytes.data(), bytes.data() + 0xB8);
}

std::string WmHackMoveConverter::patch(std::string_view hex, const MovesetUnpacked& current,
                                             const MovesetUnpacked& desired) {
    if (current == desired) return std::string(hex);
    auto bytes = saturday_night_packed_bytes(hex);
    auto& index = state_->index;
    const auto old = index.nm_pack(current.first, current.second);
    const auto next = index.nm_pack(desired.first, desired.second);
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] ^= old[i] ^ next[i];
    if (index.nm_unpack(bytes.data(), bytes.data() + 0xB8) != desired)
        fail("The packed correction would change another field; the user's moveset was kept.");
    return hex_of(bytes);
}

// ---- MkRosterBase: the facade over the same machinery (ri_wmmoves.h) ---------------------------------------------------------
std::string mkroster_norm(const std::string& latin1) { return norm(latin1); }
MkRosterBase::MkRosterBase(Roms& R, const fs::path& ri_data_dir) : p_(std::make_unique<WmMoveLib::Impl>(R)) {
    p_->init_base(ri_data_dir, R.files("wm2000"), true);
}
MkRosterBase::~MkRosterBase() = default;
Emu& MkRosterBase::ev() { return *p_->EV; }
const Bytes& MkRosterBase::van_set(int o) const { return p_->van_sets.at((size_t)o); }
MovesetUnpacked MkRosterBase::nm_unpack(const uint8_t* moves, const uint8_t* params) { return p_->nm_unpack(moves, params); }
Bytes MkRosterBase::nm_pack(const std::vector<MoveSlot>& slots, const std::vector<int>& ab) { return p_->nm_pack(slots, ab); }
MovesetUnpacked MkRosterBase::van_unpacked(int o) { return p_->van_unpacked(o); }
const std::vector<std::pair<int, std::vector<int>>>& MkRosterBase::layout() const { return p_->LAYOUT; }
const std::vector<std::vector<int>>& MkRosterBase::vals() const { return p_->VALS; }
bool MkRosterBase::can_has(int slot) const { return p_->CAN.count(slot) > 0; }
bool MkRosterBase::in_can(int slot, int v) const { return p_->in_can(slot, v); }
std::vector<int> MkRosterBase::can_order(int slot) const { return p_->CAN.at(slot).order(); }
const std::vector<int>& MkRosterBase::can_kind(int slot) const { return p_->CAN_kind.at(slot); }
int MkRosterBase::stand_in(int slot, const std::string& name, int ref) { return p_->stand_in(slot, name, ref); }
// (c2hands) WrestleMania 2000's parts: only with its ROM
static void need_wm(const RomFiles* w) { if (!w) fail("wmmoves: WrestleMania 2000's moves asked for without its ROM"); }
std::vector<int> MkRosterBase::wm_nm_move(int m) { need_wm(p_->W); return p_->nm_move(m); }
MovesetUnpacked MkRosterBase::wm_unpack(int mv_file, int ab_file) { need_wm(p_->W); return p_->wm_unpack(mv_file, ab_file); }
void MkRosterBase::port_wm_moveset(const std::string& key, int mv_file, int ab_file, int ref_ord, std::vector<std::string>& report,
                                   std::vector<MoveSlot>& out, std::vector<int>& ab) {
    need_wm(p_->W);
    p_->port_wm_moveset(key, mv_file, ab_file, ref_ord, report, out, ab);
}
const std::map<int, std::string>& MkRosterBase::vnames() const { return p_->vnames; }
std::string MkRosterBase::vname(int m) const { return WmMoveLib::Impl::get_name(p_->vnames, m); }

}  // namespace ri

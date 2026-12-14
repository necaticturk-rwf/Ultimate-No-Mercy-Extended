// ECW SK 1.2 -> v0.87.0 folder arenas. No call to the roster installer or first-start pack builder.
#include "ecw_arenas.h"
#include "ecw_house_party_rom.h"
#include "ri_arenascan.h"
#include "ri_collide.h"
#include "ri_hdrfill.h"
#include "ri_wmvenues.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <optional>

namespace importer::arenas {
using namespace ri;
namespace {
constexpr int BASES[] = {13, 17, 18, 19, 20, 21, 22};
constexpr uint32_t OVERLAY_ROM = 0x4C180, OVERLAY_RAM = 0xE1BB0, OVERLAY_SIZE = 0x27210;
constexpr uint32_t NAMES = 0x106458;
constexpr char LAYOUT[] = "c557429758f54d5bf5a3a0e42f196ccff046acd9a0e3ae66ae910ba89ca3885b";
constexpr char PAINTER[] = "3a89239bf7072497441ead2f2cc213229a21a22313a11012311407d06ffec237";

Bytes bounded(const fs::path &p, size_t max) {
    Bytes b;
    if (!read_file_if(p, b, max))
        fail("Dosya eksik veya çok büyük: %s", p.filename().string().c_str());
    return b;
}

// The first-start pack deduplicates meshes and pairs, and its IDs change with the
// combination of source games. Resolve by symbol and row from this installation.
struct Binding {
    std::map<std::string, Bytes> tables;
    Bytes pack;
    std::string stamp;

    Binding(const fs::path &root, Roms &roms) {
        const auto content = root / "content";
        if (!roms.rom("wm2000"))
            fail("0.87.0 için etkin WrestleMania 2000 (USA) arenaları gerekiyor. Kurulum yapılmadı.");
        auto layout = bounded(root / "firstrun" / "hdrfill.bin", 1 << 20);
        if (sha256_hex(layout) != LAYOUT)
            fail("Desteklenmeyen arena düzeni. Ultimate No Mercy 0.87.0 gerekli.");
        const auto hdr = read_hdrfill(layout);
        const auto note = bounded(content / "firstrun.json", 8 << 20);
        const auto startup = ojson::parse(std::string(note.begin(), note.end()));
        const auto &rec = startup.at("romimport");
        const unsigned sources = rec.at("packs_sources").get<unsigned>();
        if (!(startup.value("extras_bits", 0u) & 2) || !(sources & 2) ||
            bool(sources & 1) != bool(roms.rom("revenge")) || fs::exists(content / "reimport.txt"))
            fail("WM2000/Revenge paketleri güncel değil. Oyundaki temel arenaları kontrol edin.");
        const auto x = bounded(content / "modextra.bin", 8 << 20);
        pack = bounded(content / "wmport.bin", 128u << 20);
        stamp = sha256_hex(x);
        if (rec.at("packs").at("modextra.bin") != stamp || rec.at("packs").at("wmport.bin") != sha256_hex(pack))
            fail("Oyun paketleri ilk kurulum kaydıyla eşleşmiyor.");
        if (x.size() < 44 || memcmp(x.data(), "UNMXTRA1", 8))
            fail("modextra.bin başlığı geçersiz.");
        auto sum = sha256(x.data() + 44, x.size() - 44);
        if (memcmp(sum.data(), x.data() + 8, 32))
            fail("modextra.bin özeti hatalı.");
        size_t at = 40;
        auto take = [&]() -> uint32_t {
            if (at + 4 > x.size())
                fail("Eksik tablo başlığı.");
            const auto p = &x[at];
            at += 4;
            return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24);
        };
        if (take() != hdr.holes.size())
            fail("Arena tablo sayısı uyuşmuyor.");
        for (auto &h : hdr.holes) {
            if (take() != h.start || take() != h.size || at + h.size > x.size())
                fail("Arena tablo konumu uyuşmuyor.");
            if (h.symbol.starts_with("xring_") || h.symbol.starts_with("xclose_") || h.symbol == "wmp_files" ||
                h.symbol == "xarena_label_file" || h.symbol == "arcade_extras_in") {
                Bytes row(x.begin() + at, x.begin() + at + h.size);
                if (h.sym_at || (tables.count(h.symbol) && tables.at(h.symbol) != row))
                    fail("Çelişkili arena tablosu.");
                tables[h.symbol] = std::move(row);
            }
            at += h.size;
        }
        if (at != x.size() || !(be32(tables.at("arcade_extras_in"), 0) & 2))
            fail("WM2000 sahneleri etkin değil.");
    }

    unsigned id(const std::string &symbol, int base, size_t i = 0) const {
        const auto &b = tables.at(symbol);
        const size_t n = b.size() / 26; // 13 base rows of u16 IDs
        if (b.size() % 26 || i >= n || base < 10 || base > 22)
            fail("Arena tablo sınırı: %s", symbol.c_str());
        return be16(b, 2 * ((base - 10) * n + i));
    }
    Bytes file(unsigned id) const {
        auto &b = tables.at("wmp_files");
        if (id < 0x5000 || id - 0x5000 >= b.size() / 8)
            fail("Paket dışında arena dosyası: %04X", id);
        size_t i = (id - 0x5000) * 8, a = be32(b, i), n = be32(b, i + 4);
        if (!n || a + n > pack.size())
            fail("Arena dosya sınırı: %04X", id);
        return {pack.begin() + a, pack.begin() + a + n};
    }
};

// Draw the verified ROM name as a 128 x 32 CI4 menu row with No Mercy's own header and palette.
Bytes label(const Bytes &source, const std::string &name) {
    if (source.size() != 2096 || be16(source, 4) != 128 || be16(source, 6) != 32)
        fail("No Mercy arena etiketi hatalı.");
    Bytes out(source.begin(), source.begin() + 48);
    out.resize(2096);
    static constexpr uint8_t letters[][5] = {
        {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34},   {127, 65, 65, 34, 28},
        {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},     {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},
        {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},   {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64},
        {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},  {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},
        {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},  {38, 73, 73, 73, 50},   {1, 1, 127, 1, 1},
        {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},  {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},
        {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67}};
    // Stretch horizontally to use the available row, like the built-in labels.
    // Only the middle 16 pixels fit the vertical pitch of the ten scrolling rows.
    const std::string text = "ECW " + name;
    const int columns = int(text.size()) * 6 - 1;
    for (int x = 0; x < 124; ++x) {
        const int src = x * columns / 124;
        const int col = src % 6;
        if (col == 5)
            continue;
        int c = std::toupper(static_cast<unsigned char>(text.at(src / 6)));
        int bits = c == '.' && col == 2 ? 64 : (c >= 'A' && c <= 'Z' ? letters[c - 'A'][col] : 0);
        for (int y = 0; y < 14; ++y)
            if ((bits >> (y / 2)) & 1)
                out.at(48 + (9 + y) * 64 + (2 + x) / 2) |= (x & 1) ? 15 : 240;
    }
    return out;
}

void picture(const WmPic &p) {
    if (p.tex.size() < 8 || p.tex[2] > 1)
        fail("Eksik doku başlığı.");
    const size_t pixels = (1 + p.tex[0]) * (1 + p.tex[1]);
    if (p.tex.size() < 8 + (p.tex[2] ? pixels : (pixels + 1) / 2) || p.pal.size() < (p.tex[2] ? 512 : 32))
        fail("Eksik arena dokusu veya paleti (%zu, %zu).", p.tex.size(), p.pal.size());
}

// Match geometry and close-ups share each corresponding WM base's layout.
// Never guess file numbers or let distinct resources occupy a shared ID.
struct Output {
    Venue &out;
    const Binding &link;
    std::vector<collide::Tri> stage, crowd;
    unsigned id(const std::string &key, size_t i = 0) const { return link.id(key, out.base, i); }
    void put(unsigned key, const Bytes &bytes, bool mesh = false) {
        const auto orig = link.file(key);
        if (mesh && orig != bytes)
            fail("Temel arena geometrisi eşleşmiyor: %04X", key);
        std::string path = strf("files/%04X.bin", key);
        if (!out.files.emplace(path, bytes).second && out.files.at(path) != bytes)
            fail("Aynı dosya kimliğine farklı arena verileri: %04X", key);
    }
    void pair(unsigned key, const WmPic &pic) {
        picture(pic);
        put(key, pic.pal);
        put(key + 1, pic.tex);
    }
    // WM's bank coalesces two identical materials. In ECW 2/3 one became a
    // visible arch, the other fully transparent. Exchange the arch with a
    // single-use transparent panel in the same scene. Every original mesh,
    // transform and triangle remains present. Only zero TLUTs can share indices.
    void scene(const std::string &group, const std::vector<WmPiece> &pieces) {
        const bool match = group == "xring_set";
        std::vector<size_t> order;
        for (size_t i = 0; i < pieces.size(); ++i)
            order.push_back(i);
        auto zero = [](const WmPic &p) {
            return p.pal.size() == 32 && std::all_of(p.pal.begin(), p.pal.end(), [](auto c) { return !c; });
        };
        if (out.slot == 2 || out.slot == 3) {
            const size_t spare = match ? 2 : 1, shared = spare + 1;
            const size_t arch = match ? (out.slot == 2 ? 13 : 11) : (out.slot == 2 ? 20 : 23);
            if (id(group + "_pal", arch) != id(group + "_pal", shared) || !zero(pieces.at(spare).pic) ||
                !zero(pieces.at(shared).pic) || zero(pieces.at(arch).pic))
                fail("ECW kemer malzemesi doğrulanamadı.");
            std::swap(order[spare], order[arch]);
        }
        for (size_t i = 0; i < pieces.size(); ++i) {
            const auto &p = pieces.at(order[i]);
            auto model = id(group + "_mesh", i), material = id(group + "_pal", i);
            if (link.file(model) != pieces[i].mesh)
                fail("Sahne modeli eşleşmiyor: %04X", model);
            put(model, p.mesh);
            if (!zero(p.pic))
                pair(material, p.pic);
            else {
                picture(p.pic);
                const auto path = strf("files/%04X.bin", material + 1);
                if (out.files.count(path)) {
                    const auto &prev = out.files.at(path);
                    if (prev.size() != p.pic.tex.size() || prev[0] != p.pic.tex[0] || prev[1] != p.pic.tex[1])
                        fail("Uyumsuz şeffaf doku.");
                    pair(material, {prev, p.pic.pal});
                } else
                    pair(material, p.pic);
            }
            if (match && !collide::add_tris(p.mesh, 0, {}, stage))
                fail("Maç modeli eksik.");
        }
    }
    void convert(WmVenue &v) {
        if (!id("xarena_label_file") || id("xring_set_n") != v.stage.size() || id("xclose_n") != v.close.size())
            fail("Temel sahne parça sayısı uyuşmuyor.");
        put(id("xring_logo"), v.A.mesh, true);
        put(id("xring_logo", 1), v.A_cage, true);
        pair(id("xring_logo", 2), v.A.pic);
        auto parts = [&](const std::string &group, const std::vector<WmPiece> &pieces) {
            for (size_t i = 0; i < pieces.size(); ++i) {
                const auto &p = pieces[i];
                put(id(group + "_mesh", i), p.mesh, true);
                pair(id(group + "_pal", i), p.pic);
                if (group == "xring_barricade" && !collide::add_tris(p.mesh, 0, 300, crowd))
                    fail("Bariyer modeli eksik.");
            }
        };
        scene("xring_set", v.stage);
        scene("xclose", v.close);
        // The first rr pieces are the match set. Render the final file mapping
        // (including the two reordered arches), not the unbound input order.
        for (size_t i = 0; i < v.stage.size(); ++i) {
            auto file = [&](unsigned key) -> const Bytes & { return out.files.at(strf("files/%04X.bin", key)); };
            const auto pal = id("xring_set_pal", i);
            v.rr.at(i) = {file(id("xring_set_mesh", i)), file(pal + 1), file(pal), 0};
        }
        parts("xring_apron", v.apron);
        parts("xring_floor", v.floor);
        parts("xring_barricade", v.barricade);
        parts("xring_corner", v.corner);
        for (size_t i = 0; i < v.apron.size(); ++i)
            put(id("xring_apron_mesh_cage", i), v.apron_cage.at(i), true);
        for (size_t i = 0; i < v.floor.size(); ++i)
            put(id("xring_floor_mesh", i + 2), v.floor_cage.at(i), true);
        for (size_t i = 0; i < v.corner.size(); ++i)
            put(id("xring_corner_mesh", i + 3), v.corner_cage.at(i), true);
        for (int g = 0; g < 5; ++g) {
            auto key = g ? strf("xring_g%d", g) : std::string("xring_stands");
            for (size_t i = 0; i < v.groups[g].size(); ++i) {
                const auto &item = v.groups[g][i];
                put(id(key + "_mesh", i), item.mesh, true);
                pair(id(key + "_pal_a", i), item.a);
                if (g)
                    pair(id(key + "_pal_b", i), item.b);
                if (!collide::add_tris(item.mesh, 0, 300, crowd))
                    fail("Seyirci modeli eksik.");
            }
        }
        collide::Collide grid;
        std::string error;
        if (!collide::result_of(stage, crowd, grid, error) || grid.walk_cells <= 0 || grid.path.empty())
            fail("Geçersiz çarpışma alanı: %s", error.c_str());
        out.details["collision"] = {{"base", out.base},      {"walk_cells", grid.walk_cells},
                                    {"walls", grid.n_walls}, {"bounds_xxzz", grid.bbox},
                                    {"front", grid.front},   {"stage_triangles", stage.size()}};
    }
};

std::string source_name(const Bytes &ram, int slot) {
    const auto p = be32(ram, NAMES + 4 * slot);
    if (p < 0x801063EC || p >= 0x80106458)
        fail("Arena adı adresi geçersiz.");
    std::string s;
    for (size_t i = p & 0x7fffff; i < NAMES && ram.at(i); ++i)
        s += char(ram[i]);
    if (s.empty() || s.size() > 20)
        fail("Arena adı uzunluğu geçersiz.");
    return s;
}

} // namespace

uint64_t Venue::size() const {
    uint64_t bytes = 0;
    for (auto &[name, b] : files)
        bytes += b.size();
    return bytes;
}

void verify_pack(const Catalog &catalog) {
    Roms roms(catalog.root / "roms");
    if (!roms.rom("nomercy") || Binding(catalog.root, roms).stamp != catalog.pack)
        fail("Oyun paketi değişti. Yeniden tarayın.");
}

Catalog scan(const fs::path &game, const fs::path &source) {
    Catalog result;
    result.root = fs::canonical(game);
    if (!fs::is_regular_file(result.root / "Ultimate No Mercy.exe"))
        fail("Ultimate No Mercy.exe klasörünü seçin.");
    Roms roms(result.root / "roms");
    auto rom = source.empty() ? roms.rom(ECW_HOUSE_PARTY_GAME) : std::make_shared<const Bytes>(read_rom_file(source));
    const auto &info = *game_info(ECW_HOUSE_PARTY_GAME);
    if (!rom || rom->size() != info.exact_size || sha256_hex(*rom) != info.sha256 || sha1_hex(*rom) != info.sha1)
        fail("Doğrulanmış ECW House Party SK USA v1.2 ROM'u gerekli.");
    auto nm = roms.files("nomercy");
    if (!nm || sha256_hex(nm->rom()) != "fc561fce443010b114cc8ea41226772b7b2a2d33055be163fad91ac9c3b096cb")
        fail("roms klasöründe WWF No Mercy USA Rev 1 gerekli.");
    auto frozen = result.root / "firstrun" / "romimport" / "frozen";
    if (sha256_hex(bounded(frozen / "wm_painter_order.json", 1 << 20)) != PAINTER)
        fail("Sahne çizim sırası doğrulanamadı.");
    EcwHousePartyRom ecw(*rom);
    auto ram = ecw.ram_image();
    std::memcpy(ram.data() + OVERLAY_RAM, rom->data() + OVERLAY_ROM, OVERLAY_SIZE);
    const auto scenes = wm3d_scenes(ram), venues = wm_venues(ram);
    RomFiles files(rom, info);
    std::optional<Binding> binding;
    try {
        binding.emplace(result.root, roms);
        result.pack = binding->stamp;
    } catch (const std::exception &e) {
        result.warning = e.what();
    }
    for (int i = 0; i < int(std::size(BASES)); ++i) {
        Venue row{i, BASES[i], strf("ecw_house_party_sk_v1_2_arena_%02d", i), source_name(ram, i)};
        const auto &sc = scenes.at("scenes").at(i);
        auto v = wm_venue(i, files, scenes, venues, frozen);
        row.details = {
            {"source_id", row.id},
            {"slot", i},
            {"name", row.name},
            {"based_on", row.base},
            {"collection", ECW_HOUSE_PARTY_TITLE},
            {"sha256", info.sha256},
            {"geometry_bank", sc.at("geo_file")},
            {"texture_bank", sc.at("tex_file")},
            {"stage_parts", v.stage.size()},
            {"entrance_parts", v.close.size()},
            {"screen", v.has_screen},
            {"compatibility", "GEOMETRY_AND_TEXTURE"},
            {"inherited",
             {"collision", "paths", "camera", "ropes", "lights", "menu photo", "VS background", "video playback"}}};
        if (binding) {
            Output{row, *binding}.convert(v);
            row.files["label.bin"] = label((*nm)(0x462B), row.name);
            row.details["pack"] = result.pack;
            auto json = row.details.dump(2) + "\n";
            row.files["arena.json"] = Bytes(json.begin(), json.end());
        }
        row.preview = wm_venue_preview(v);
        result.rows.push_back(std::move(row));
    }
    check_inventory(result);
    return result;
}
} // namespace importer::arenas

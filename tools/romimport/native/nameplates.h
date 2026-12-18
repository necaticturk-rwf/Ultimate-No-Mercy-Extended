#pragma once
#include "../../../mod/nameplates/plates.h"
#include "ri_roms.h"

namespace plates {
inline constexpr char rev256[] = "66c137d326565c6f31f992daba8f67c0aee7f025a142dd249d27019708014b60";

inline RomFiles source(const fs::path& rom) {
    auto data = std::make_shared<Bytes>(read_rom_file(rom));
    const auto& info = *game_info("revenge");
    if (data->size() != 16777216 || sha1_hex(*data) != info.sha1 || sha256_hex(*data) != rev256)
        fail("Orijinal WCW/nWo Revenge USA ROM’u doğrulanamadı.");
    return RomFiles(data, info);
}

inline Bytes extract(const RomFiles& files, const Show& s) {
    auto& rom = files.rom();
    auto scene = 0x755f4 + s.venue*52;
    auto pos = be32(rom,scene+16) - 0x80053890u;
    if (be16(rom,scene+2)!=s.bank || pos<0x75518 || pos>0x755c0)
        fail("Giriş tablosu uyuşmuyor.");
    const Bytes& bank = files(s.bank);
    Bytes result;
    for (auto& l : s.layers) {
        auto i=be16(rom,pos);
        if (bank.size()<4 || i!=l.index || i>=be32(bank,0) || 8+4u*i>bank.size() ||
            rom[pos+2]>8 || rom[pos+3]>8 || (1<<rom[pos+2])!=l.tw || (1<<rom[pos+3])!=l.th ||
            sx16(be16(rom,pos+4))!=l.x || sx16(be16(rom,pos+6))!=l.y ||
            be16(rom,pos+8)!=l.width || be16(rom,pos+10)!=l.height)
            fail("İsimlik katmanı bulunamadı.");
        size_t start=be32(bank,4+4*i);
        if (start+l.bytes()>bank.size() || be32(bank,start)!=0x54455800 ||
            be32(bank,start+8)!=0x04020010)
            fail("TEX biçimi hatalı.");
        // Starrcade's first quad uses only a 16x16 tile of the 64x64
        // entry. Retain the complete native TEX for each reference.
        size_t len=48+size_t(be16(bank,start+4))*be16(bank,start+6)/2;
        if (len>2096 || start+len>bank.size()) fail("TEX boyutu hatalı.");
        result.insert(result.end(),bank.begin()+start,bank.begin()+start+len);
        pos+=12;
    }
    if (be16(rom,pos) || sha256_hex(result)!=s.digest) fail("TEX özeti uyuşmuyor.");
    return result;
}

using Selection=std::set<std::string>;
fs::path install(const fs::path& game, const fs::path& rom, const Selection& ids);
fs::path assign(const fs::path& game, int arena, const std::string& id);
fs::path upgrade(const fs::path& game);
fs::path undo(const fs::path& game);
std::string installed_version(const fs::path& game);
fs::path report(const fs::path& game);
void compatible(const fs::path& game);
} // namespace plates

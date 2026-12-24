// Developer tool (2026-12-24, universal moveset audit): convert every installable record of Saturday Night, ECW House Party
// and Hulkamania 64 with the given fix bits, and write one JSON per record (packed moveset, slots, own move names,
// animation hashes -- never the animation bytes -- and the converter's report). With "calibrate" instead of fix bits it
// prints WmHackMoveConverter::taunt_calibration(). Reads the ROMs from <game>/roms; writes nothing into the game folder.
//
//   conv_dump <game folder> <out dir> <fix bits> [sn|ecw|hulk]
//   conv_dump <game folder> calibrate
//
// Fix bits (ri_saturdaynight.h): 15 = Original ROM Accurate as imported today, 31 = Enhanced, 47 = Hulkamania's
// pre-2.0 taunts, +64 = WM_HACK_MOVESET_V3. Build with the importer engine sources (see build_ri.ps1); the cloud
// session builds it on Linux with g++ -std=c++20 against the same objects. Compare outputs with moveset_regression.py.
#include "ri_saturdaynight.h"
#include "ri_wmhack.h"
#include "ecw_house_party_rom.h"
#include "hulkamania_rom.h"
#include "ri_json.h"
#include <cstdio>
#include <fstream>
#include <iostream>
using namespace ri;
int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: conv_dump <game> <out> <fixes> [sn|ecw|hulk] | conv_dump <game> calibrate\n"); return 2; }
    try {
        fs::path game = argv[1];
        Roms roms(game / "roms");
        if (std::string_view(argv[2]) == "calibrate") {
            auto r = roms.rom(SATURDAY_NIGHT_GAME);
            if (!r) fail("the Saturday Night ROM is needed for the target tables");
            WmHackMoveConverter c(roms, game / "firstrun/romimport", SaturdayNightRom(*r));
            std::cout << c.taunt_calibration().dump() << "\n";
            return 0;
        }
        if (argc < 4) fail("fix bits missing");
        fs::path out = argv[2];
        const unsigned fixes = unsigned(std::stoul(argv[3]));
        const std::string only = argc > 4 ? argv[4] : "";
        const auto run = [&](const WmHackRom& src, const char* tag) {
            if (!only.empty() && only != tag) return;
            fs::create_directories(out / tag);
            WmHackMoveConverter c(roms, game / "firstrun/romimport", src);
            int n = 0, bad = 0;
            for (const auto& r : src.roster()) {
                if (!r.moves || !r.abilities || !installable(src.role(r))) continue;
                const auto id = src.id(r);
                ojson j;
                try {
                    auto m = c.convert(r, fixes);
                    ojson anims = ojson::object();
                    for (const auto& [k, v] : m.animations) anims[k] = sha256_hex(v);
                    j = {{"id", id}, {"packed", m.packed_hex}, {"slots", m.slots}, {"own", m.own_moves},
                         {"anims", anims}, {"report", m.report}, {"review", m.review}};
                    ++n;
                } catch (const std::exception& e) { j = {{"id", id}, {"error", e.what()}}; ++bad; }
                std::ofstream(out / tag / (id + ".json")) << j.dump(1);
            }
            fprintf(stderr, "%s: %d converted, %d errors\n", tag, n, bad);
        };
        if (auto r = roms.rom(SATURDAY_NIGHT_GAME)) run(SaturdayNightRom(*r), "sn");
        if (auto r = roms.rom("ecw_house_party_sk_1_2")) run(EcwHousePartyRom(*r), "ecw");
        if (auto r = roms.rom("hulkamania64_beta2")) run(HulkamaniaBeta2Rom(*r), "hulk");
    } catch (const std::exception& e) { fprintf(stderr, "ERROR: %s\n", e.what()); return 1; }
}

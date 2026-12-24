// Hulkamania 64 - Beta 2 Release: a versioned, read-only source profile for the selective importer.
//
// The ROM is a WWF WrestleMania 2000 (USA) build with an extended AKI file loader and a large amount of Expansion Pak
// code installed at run time. Only the parts verified against the exact ROM are modelled here; everything the hack
// resolves through code that has not been reconstructed yet is refused instead of guessed. See
// importer-research/hulkamania-beta2/ROM_ANALYSIS.md for the evidence behind every constant.
#pragma once
#include "ri_json.h"
#include "ri_roms.h"
#include "ri_wmhack.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>

namespace ri {

class Emu;

inline constexpr char HULKAMANIA_BETA2_TITLE[] = "Hulkamania 64 - Beta 2 Release";

// How the hack's own file-info routine (RAM 0x80003DD4) resolves a file number.
enum class HulkamaniaRoute {
    table,             // the 0x4688-boundary table at ROM 0x03FA0000 (data base 0x144AA0)
    relocation_a,      // IDs 0x1DF3..0x281B: (ROM offset, size) pairs at ROM 0x03F60000, stored unpacked
    relocation_b,      // IDs 0x2831..0x2833: (ROM offset, size) pairs at ROM 0x036B00E0, stored unpacked
    runtime_override,  // IDs routed into Expansion Pak code that is not reconstructed yet
    invalid,
};
const char* hulkamania_route_name(HulkamaniaRoute route);

// What a runtime roster entry is. The base half (0..0x4B) is WrestleMania 2000's static table; the expansion half
// (0x4C..0xD8) is installed at boot from the hack's data block.
enum class HulkamaniaSlot { base, expansion_named, expansion_placeholder, expansion_unresolved };

struct HulkamaniaArena {
    int slot = 0;
    std::string name;
    uint32_t name_address = 0;
    bool wm_venue_table = false;   // venue 0..6 keep WrestleMania 2000's static venue tables
    ojson components;              // what the source tables reference (catalog only)
};

class HulkamaniaBeta2Rom final : public WmHackRom {
public:
    explicit HulkamaniaBeta2Rom(std::span<const uint8_t> rom);
    const char* game() const override { return HULKAMANIA_BETA2_GAME; }
    const char* title() const override { return HULKAMANIA_BETA2_TITLE; }
    std::span<const uint8_t> bytes() const override { return rom_; }
    Bytes file(uint32_t id) const override;
    // Main segment and the boot-time copies verified so far. Every other Expansion Pak word holds a MIPS break
    // instruction, so source code that would run unreconstructed hack code stops instead of producing data.
    Bytes ram_image() const override;
    // Rebuild the image as importer builds before 2026-12-22 did (the boot flag at 0x8004A050 left clear). Only the
    // existing-installation repair uses it, to regenerate what those builds wrote; never an import.
    void set_legacy_image(bool legacy) { legacy_image_ = legacy; }
    const std::vector<WmRecord>& roster() const override { return records_; }
    WmHackRole role(const WmRecord& record) const override;
    std::string id(const WmRecord& record) const override;

    HulkamaniaRoute route(uint32_t id) const;
    HulkamaniaSlot slot_kind(const WmRecord& record) const;
    bool named(const WmRecord& record) const;
    const std::vector<HulkamaniaArena>& arenas() const { return arenas_; }
    std::string arena_id(const HulkamaniaArena& arena) const;
    // Whether a file can be read without unreconstructed code, and why not.
    std::optional<std::string> file_problem(uint32_t id) const;
    ojson profile() const;                                  // fingerprint and structural checks (for reports)
    ojson wrestler_catalog_entry(const WmRecord& record) const;
    int distinct_attires(const WmRecord& record) const;

private:
    std::span<const uint8_t> mapped(uint32_t address) const;
    std::vector<HulkamaniaArena> read_arenas() const;
    void read_expansion();
    // Files the hack's own Expansion Pak route code locates (IDs 0x43D4..0x43F4 and 0x4689..0x49BD): the descriptor
    // {ROM start, ROM end, decoded size, packed read length} its file-info routine 0x80003DD4 writes.
    std::optional<std::array<uint32_t, 4>> runtime_descriptor(uint32_t id) const;
    mutable std::shared_ptr<Emu> route_emu_;
    mutable std::map<uint32_t, std::optional<std::array<uint32_t, 4>>> runtime_files_;
    std::span<const uint8_t> rom_;
    std::vector<uint32_t> table_;
    std::vector<WmRecord> records_;
    std::vector<HulkamaniaSlot> kinds_;
    std::vector<HulkamaniaArena> arenas_;
    std::set<int> shared_moves_;
    bool legacy_image_ = false;
};

const char* hulkamania_role_name(WmHackRole role);
const char* hulkamania_slot_name(HulkamaniaSlot kind);

}  // namespace ri

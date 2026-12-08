// WCW Saturday Night Remastered USA v1.0: the observed static layout and the Pillman preview.
#pragma once
#include "ri_json.h"
#include "ri_wmmoves.h"

namespace ri {

inline constexpr char SATURDAY_NIGHT_TITLE[] = "WCW Saturday Night Remastered USA v1.0";
inline constexpr char SATURDAY_NIGHT_PILLMAN_ID[] = "saturday_night_usa_1_0_0503_brian_pillman";
inline constexpr int SATURDAY_NIGHT_PREVIEW_VERSION = 2;

// The contiguous file table loaded by the exact USA v1.0 boot code.
class SaturdayNightRom {
public:
    explicit SaturdayNightRom(std::span<const uint8_t> rom);
    WmRecord pillman() const;                   // validates the roster layout before selecting the pilot
    Bytes file(uint32_t id) const;
    std::span<const uint8_t> bytes() const { return rom_; }
    Bytes ram_image() const;                    // the two observed static mappings, in an otherwise empty RDRAM image

private:
    std::span<const uint8_t> mapped(uint32_t address) const;
    std::span<const uint8_t> stored(uint32_t id, bool& compressed) const;
    std::span<const uint8_t> rom_;
};

// Source bytecode is only reached through this entry point, after Roms verifies the exact normalized fingerprint.
// Null means no matching ROM or recognizable unsupported revision. All other results are diagnostic manifests.
ojson saturday_night_preview(Roms& roms, const fs::path& importer_data);

// Candidate IDs are inspected against the target's actual packing lists. No moves or abilities are packed here.
ojson saturday_night_move_candidates(Roms& roms, const fs::path& importer_data, const SaturdayNightRom& source,
                                   const MovesetUnpacked& moveset);

struct SaturdayNightMoves {
    std::string packed_hex;
    ojson slots;
    ojson own_moves;
    std::map<std::string, Bytes> animations;
    ojson report;
};

// Converts the exact pilot's match list and the stock edit-compatible representation.
SaturdayNightMoves saturday_night_moves(Roms& roms, const fs::path& importer_data, const SaturdayNightRom& source,
                                        const WmRecord& pilot);

}  // namespace ri

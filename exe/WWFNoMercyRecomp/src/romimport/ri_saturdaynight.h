// WCW Saturday Night Remastered USA v1.0: its file table, roster and move conversion.
#pragma once
#include "ri_json.h"
#include "ri_wmhack.h"
#include "ri_wmmoves.h"

namespace ri {

inline constexpr char SATURDAY_NIGHT_TITLE[] = "WCW Saturday Night Remastered USA v1.0";
inline constexpr char SATURDAY_NIGHT_PILLMAN_ID[] = "saturday_night_usa_1_0_0503_brian_pillman";
inline constexpr int SATURDAY_NIGHT_PREVIEW_VERSION = 2;

// The contiguous file table loaded by the exact USA v1.0 boot code.
class SaturdayNightRom final : public WmHackRom {
public:
    explicit SaturdayNightRom(std::span<const uint8_t> rom);
    const std::vector<WmRecord>& roster() const override { return records_; }
    WmRecord pillman() const;                   // compatibility entry point for the original pilot commands
    Bytes file(uint32_t id) const override;
    std::span<const uint8_t> bytes() const override { return rom_; }
    Bytes ram_image() const override;
    const char* game() const override { return SATURDAY_NIGHT_GAME; }
    const char* title() const override { return SATURDAY_NIGHT_TITLE; }
    WmHackRole role(const WmRecord& record) const override;
    std::string id(const WmRecord& record) const override;

private:
    std::vector<WmRecord> read_roster() const;
    std::span<const uint8_t> mapped(uint32_t address) const;
    std::span<const uint8_t> stored(uint32_t id, bool& compressed) const;
    std::span<const uint8_t> rom_;
    std::vector<WmRecord> records_;
};

using SaturdayNightRole = WmHackRole;
SaturdayNightRole saturday_night_role(const WmRecord& record);
const char* saturday_night_role_name(SaturdayNightRole role);
std::string saturday_night_id(const WmRecord& record);
std::string saturday_night_text(const std::string& latin1);
ojson saturday_night_relations(const std::vector<int>& abilities, const std::map<int, std::string>& stable_ids);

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
    ojson review;
};

enum SaturdayNightFix : unsigned {
    SN_STANCE = 1, SN_SIGNATURE_MOVES = 2, SN_CPU = 4,
    SN_ALL_FIXES = SN_STANCE | SN_SIGNATURE_MOVES | SN_CPU,
    WM_HACK_POLISH_V2 = 8,
    WM_HACK_ENHANCED = 16,
    // Hulkamania 64 only: the taunt choice of importer builds before 2026-12-22 (source animations on stock carriers).
    // Never used for an import: the repair regenerates that earlier output with it, to tell importer-written values
    // from the player's own edits.
    WM_HACK_LEGACY_TAUNTS = 32,
    // (2026-12-24, universal moveset & taunt overhaul, importer 3.0) Saturday Night, ECW House Party and Hulkamania 64:
    // the Hulkamania native-taunt order for every source, the closest compatible stock carrier for a source animation
    // (identical candidates first), the verified native reversal children for every source, and review candidates for
    // empty taunt slots (reported, never applied). Without the bit the output is byte-identical to the earlier builds,
    // which the repair needs to tell importer-written values from the player's edits. Monday Night Raw is left out
    // until its ROM is verified.
    WM_HACK_MOVESET_V3 = 64,
};

// Reuse the ROM animation indices, move records and packing state for a whole conversion session.
class WmHackMoveConverter {
public:
    WmHackMoveConverter(Roms& roms, const fs::path& importer_data, const WmHackRom& source);
    ~WmHackMoveConverter();
    SaturdayNightMoves convert(const WmRecord& record, unsigned fixes = SN_ALL_FIXES);
    MovesetUnpacked unpack(std::string_view hex);
    // Apply only the bits needed by the requested decoded changes, retaining opaque user data.
    std::string patch(std::string_view hex, const MovesetUnpacked& current, const MovesetUnpacked& desired);
    // (2026-12-24, universal moveset audit) Read-only: No Mercy's move database as the converter sees it (every move with a
    // record: name, record type, flags, damage bytes, animation files and their end levels, the slots that may hold it in
    // both packing layouts) and this source's move names. Nothing in it is guessed: raw record bytes plus the fields the
    // engine code names (mod/src/movex.c).
    ojson move_index();
    // (2026-12-24, importer 3.0) Read-only calibration data for TAUNT_FLOOR: the taunt_motion_similarity of every pair of
    // different stock taunts (actor files, slots 227..235), as a histogram over 0..100.
    ojson taunt_calibration();
private:
    struct State;
    std::unique_ptr<State> state_;
};
using SaturdayNightMoveConverter = WmHackMoveConverter;

}  // namespace ri

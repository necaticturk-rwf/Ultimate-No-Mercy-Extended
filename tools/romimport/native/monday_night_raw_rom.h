#pragma once
#include "ri_roms.h"
#include "ri_wmhack.h"

namespace ri {

inline constexpr char MONDAY_NIGHT_RAW_TITLE[] = "Monday Night Raw 1.1";

class MondayNightRawRom final : public WmHackRom {
public:
    explicit MondayNightRawRom(std::span<const uint8_t> rom);
    const char* game() const override { return MONDAY_NIGHT_RAW_GAME; }
    const char* title() const override { return MONDAY_NIGHT_RAW_TITLE; }
    std::span<const uint8_t> bytes() const override { return rom_; }
    Bytes file(uint32_t id) const override;
    Bytes ram_image() const override;
    const std::vector<WmRecord>& roster() const override { return records_; }
    WmHackRole role(const WmRecord& record) const override;
    std::string id(const WmRecord& record) const override;

private:
    std::span<const uint8_t> rom_;
    const GameInfo& bank_;
    std::vector<WmRecord> records_;
};

} // namespace ri

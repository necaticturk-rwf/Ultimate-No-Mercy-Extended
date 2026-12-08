#pragma once
#include "ri_wmroster.h"

namespace ri {

enum class WmHackRole { wrestler, woman, manager, valet, edit, dummy };

inline bool installable(WmHackRole role) { return role != WmHackRole::edit && role != WmHackRole::dummy; }

// Each version decodes its own file bank, records and RAM mapping before sharing the WM loaders.
class WmHackRom {
public:
    virtual ~WmHackRom() = default;
    virtual const char* game() const = 0;
    virtual const char* title() const = 0;
    virtual std::span<const uint8_t> bytes() const = 0;
    virtual Bytes file(uint32_t id) const = 0;
    virtual Bytes ram_image() const = 0;
    virtual const std::vector<WmRecord>& roster() const = 0;
    virtual WmHackRole role(const WmRecord& record) const = 0;
    virtual std::string id(const WmRecord& record) const = 0;
};

} // namespace ri

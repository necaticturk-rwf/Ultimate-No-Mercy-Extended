#pragma once
#include <windows.h>
#include "ri_json.h"
#include "ri_roms.h"

namespace importer::detail {

inline ri::fs::path installation(const ri::fs::path& game) {
    const auto root = ri::fs::absolute(game).lexically_normal();
    if (!ri::fs::is_regular_file(root / "Ultimate No Mercy.exe"))
        ri::fail("Choose the folder containing Ultimate No Mercy.exe.");
    return root;
}

class InstallationLock {
public:
    explicit InstallationLock(const ri::fs::path& game) {
        const auto lock = game / ".unm-roster-import.lock";
        handle_ = CreateFileW(lock.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
            FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE)
            ri::fail("The importer could not lock this installation (Windows error %lu).", GetLastError());
    }
    ~InstallationLock() { CloseHandle(handle_); }
    InstallationLock(const InstallationLock&) = delete;
    InstallationLock& operator=(const InstallationLock&) = delete;
private:
    HANDLE handle_ = INVALID_HANDLE_VALUE;
};

ri::ojson add_saturday_night_rivals(const ri::fs::path& root, ri::Roms& roms);
ri::ojson add_monday_night_raw_rivals(const ri::fs::path& root, ri::Roms& roms);
ri::ojson add_ecw_house_party_rivals(const ri::fs::path& root, ri::Roms& roms);
void check_game_closed(const ri::fs::path& root);
void check_no_pending_polish(const ri::fs::path& root);

} // namespace importer::detail

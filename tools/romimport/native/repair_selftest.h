#pragma once
// A synthetic installation for the repair tests (2026-12-23, importer 2.0.1): no ROM bytes, no game asset -- every file is
// made of deterministic filler. ri_cli hulkamania-repair-fixture <dir> writes:
//   <dir>/game      a large installation: 58 Saturday Night, 67 Monday Night Raw, 64 ECW and 34 Hulkamania 64 wrestlers,
//                   select_pages.json, saves, settings, an arena, custom media and user edits (see repair_selftest.cpp)
//   <dir>/fixture   <id>/old (what the earlier build wrote) and <id>/new (what the corrected build writes) per Hulkamania
//                   wrestler, for preview_hulkamania_repair's test mode (RepairHooks::fixture)
//   <dir>/expected.json  what the repair must do per wrestler, for the test scripts
#include <filesystem>

namespace importer {
void write_repair_fixture(const std::filesystem::path& dir);
}

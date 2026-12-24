#pragma once
// The text the importer window shows for a rötuş / repair preview and its result (2026-12-23, importer 2.0.1).
// Moved out of importer_window.cpp so the same code runs in ri_cli and the Windows CI. The cause of the 2.0 repair crash
// was here: the window read report["packs"][i].at("profile"), which the repair report did not have, and the exception
// left the window procedure and ended the process with no message. Every read below tolerates a missing or
// differently typed field: a report the text does not expect gives a shorter text, never an exception.
#include <string>
#include <vector>
#include "../../../exe/WWFNoMercyRecomp/src/romimport/ri_json.h"

namespace importer {

// The Turkish label of a status value ("change" -> "Önerilen"), or the value itself.
std::string status_label(const std::string& value);
// The preview's lines (UTF-8, no line ends).
std::vector<std::string> preview_lines(const ri::ojson& review);
// The applied/rolled-back result's lines: backup, files kept, errors.
std::vector<std::string> result_lines(const ri::ojson& result);

} // namespace importer

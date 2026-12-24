#pragma once
// Persistent diagnostics for the importer (2026-12-23, Hulkamania importer 2.0.1). The user's Windows test of 2.0: the
// repair ran a while and the window closed with no message and no log. Every repair (and any crash) now leaves a
// timestamped log in <game>\import-reports\diagnostics\, each line flushed to the operating system as it is written so
// it survives the process ending. No ROM bytes, tokens or credentials are ever written: paths, IDs, counts, messages.
#include <filesystem>
#include <string>

namespace importer::diag {

constexpr const char* IMPORTER_VERSION = "2.0.1";
const char* importer_commit();          // the build's commit (UNM_IMPORTER_COMMIT), or "local"

// Opens a new log for one operation (kind: "repair", "import", ...) in game/import-reports/diagnostics. Returns its path
// (empty if it could not be created: the operation goes on, the log is not a reason to fail). Closes an earlier log.
std::filesystem::path start(const std::filesystem::path& game, const char* kind);
// One line, timestamped, flushed. Thread-safe. Without a started log: nothing.
void line(const std::string& text);
void linef(const char* format, ...);
std::filesystem::path current();
// The operation's end ("FINAL ..." line) and close.
void finish(const std::string& status);
// Process memory (working set, private bytes) as text, where Windows reports it.
std::string memory();

// Native crash and std::terminate handlers: they write what is known to the open log (or a fallback log beside the
// importer) and show a Turkish message box, so the importer never disappears without a word.
void install_crash_handlers(bool gui);
// Windows: replaces argc/argv with the command line in UTF-8 (the C runtime gives the ANSI code page, which loses
// Turkish and other letters in paths). Elsewhere: nothing.
void utf8_arguments(int& argc, char**& argv);
// Call at the start of a worker thread: leaves stack for the crash handler after a stack overflow.
void worker_thread_started();

} // namespace importer::diag

// Persistent diagnostics (diagnostics.h). Windows is the product; the POSIX branches exist only so the cloud test
// harness can build the same backend.
#include "diagnostics.h"
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <mutex>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <shellapi.h>
#endif
#include <vector>

// UNM_IMPORTER_COMMIT: a bare token (-DUNM_IMPORTER_COMMIT=9f9f7cedd4a3), made a string here; quotes do not survive
// PowerShell's native argument passing.
#define UNM_TEXT2(x) #x
#define UNM_TEXT(x) UNM_TEXT2(x)
#ifdef UNM_IMPORTER_COMMIT
#define UNM_COMMIT_TEXT UNM_TEXT(UNM_IMPORTER_COMMIT)
#else
#define UNM_COMMIT_TEXT "local"
#endif

namespace fs = std::filesystem;

namespace importer::diag {
namespace {
std::string u8(const fs::path& p) { const auto t = p.u8string(); return std::string(t.begin(), t.end()); }
std::mutex lock;
FILE* file = nullptr;
fs::path where;
std::atomic<bool> gui_mode{false};

std::string stamp(bool for_name) {
    const auto now = std::chrono::system_clock::now();
    const auto t = std::chrono::system_clock::to_time_t(now);
    const auto ms = int(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char text[64];
    if (for_name) std::snprintf(text, sizeof(text), "%04d%02d%02d-%02d%02d%02d-%03d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                                tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
    else std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d:%02d.%03d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                       tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
    return text;
}

void write_locked(const std::string& text) {
    if (!file) return;
    std::fprintf(file, "%s  %s\n", stamp(false).c_str(), text.c_str());
    std::fflush(file);   // (into the operating system's cache: kept if the process ends)
}

std::string os_text() {
#ifdef _WIN32
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    OSVERSIONINFOW info{sizeof(info)};
    if (const auto ntdll = GetModuleHandleW(L"ntdll.dll"))
        if (const auto get = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion"))))
            get(&info);
    SYSTEM_INFO system{};
    GetNativeSystemInfo(&system);
    const char* arch = system.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? "x64" :
                       system.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64 ? "ARM64" : "other";
    char text[128];
    std::snprintf(text, sizeof(text), "Windows %lu.%lu build %lu, %s, %u processors", info.dwMajorVersion, info.dwMinorVersion,
                  info.dwBuildNumber, arch, unsigned(system.dwNumberOfProcessors));
    return text;
#else
    return "POSIX test build";
#endif
}

fs::path fallback_path() {
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, buffer.data(), DWORD(buffer.size()));
    if (n && n < buffer.size()) return fs::path(buffer.substr(0, n)).parent_path() / "importer-crash.log";
#endif
    return "importer-crash.log";
}

void crash_note(const std::string& text) {
    // Never blocks on the lock: a crash can happen while another thread holds it.
    if (lock.try_lock()) {
        if (!file) {
            std::error_code ignored;
            where = fallback_path();
#ifdef _WIN32
            file = _wfopen(where.c_str(), L"ab");
#else
            file = std::fopen(where.c_str(), "ab");
#endif
        }
        write_locked(text);
        lock.unlock();
    }
#ifdef _WIN32
    if (gui_mode) {
        const std::string shown = "Importer beklenmeyen bir hatayla karşılaştı ve kapanacak.\n\n" + text +
            "\n\nAyrıntılar şu tanı dosyasında:\n" + u8(where);
        std::wstring wide(MultiByteToWideChar(CP_UTF8, 0, shown.c_str(), int(shown.size()), nullptr, 0), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, shown.c_str(), int(shown.size()), wide.data(), int(wide.size()));
        MessageBoxW(nullptr, wide.c_str(), L"Ultimate No Mercy Importer", MB_OK | MB_ICONERROR | MB_TOPMOST);
    }
#endif
}

#ifdef _WIN32
LONG WINAPI unhandled(EXCEPTION_POINTERS* info) {
    char text[256];
    std::snprintf(text, sizeof(text), "CRASH native exception 0x%08lX at %p (thread %lu)%s",
                  info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 0ul,
                  info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionAddress : nullptr, GetCurrentThreadId(),
                  info && info->ExceptionRecord && info->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW ? " (stack overflow)" : "");
    crash_note(text);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

[[noreturn]] void terminated() {
    std::string text = "CRASH std::terminate";
    if (const auto current = std::current_exception()) {
        try { std::rethrow_exception(current); }
        catch (const std::exception& e) { text += std::string(": uncaught exception: ") + e.what(); }
        catch (...) { text += ": uncaught non-standard exception"; }
    }
    crash_note(text);
    std::_Exit(3);
}
} // namespace

const char* importer_commit() { return UNM_COMMIT_TEXT; }

fs::path start(const fs::path& game, const char* kind) {
    std::lock_guard<std::mutex> guard(lock);
    if (file) { write_locked("FINAL superseded by a new log"); std::fclose(file); file = nullptr; }
    std::error_code error;
    const auto folder = game / "import-reports" / "diagnostics";
    fs::create_directories(folder, error);
    where = folder / (std::string(kind) + "-" + stamp(true) + ".log");
#ifdef _WIN32
    file = _wfopen(where.c_str(), L"wb");   // (msvcrt has no "x" mode: the millisecond stamp keeps names unique)
#else
    file = std::fopen(where.c_str(), "wb");
#endif
    if (!file) { where.clear(); return {}; }
    write_locked(std::string("Ultimate No Mercy Importer ") + IMPORTER_VERSION + " (commit " + importer_commit() + ")");
    write_locked("System: " + os_text());
    write_locked("Game folder: " + u8(game));
    write_locked("Memory: " + memory());
    return where;
}

void line(const std::string& text) {
    std::lock_guard<std::mutex> guard(lock);
    write_locked(text);
}

void linef(const char* format, ...) {
    char text[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    line(text);
}

fs::path current() {
    std::lock_guard<std::mutex> guard(lock);
    return file ? where : fs::path();
}

void finish(const std::string& status) {
    std::lock_guard<std::mutex> guard(lock);
    if (!file) return;
    write_locked("Memory: " + memory());
    write_locked("FINAL " + status);
    std::fclose(file);
    file = nullptr;
}

std::string memory() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX counters{};
    counters.cb = sizeof(counters);
    using GetInfo = BOOL(WINAPI*)(HANDLE, PROCESS_MEMORY_COUNTERS*, DWORD);
    auto get = reinterpret_cast<GetInfo>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32GetProcessMemoryInfo")));
    if (get && get(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters))) {
        char text[96];
        std::snprintf(text, sizeof(text), "working set %zu MiB, private %zu MiB, peak %zu MiB", counters.WorkingSetSize >> 20,
                      counters.PrivateUsage >> 20, counters.PeakWorkingSetSize >> 20);
        return text;
    }
#endif
    return "not available";
}

void install_crash_handlers(bool gui) {
    gui_mode = gui;
#ifdef _WIN32
    SetUnhandledExceptionFilter(unhandled);
    ULONG reserve = 64 * 1024;
    SetThreadStackGuarantee(&reserve);
#endif
    std::set_terminate(terminated);
}

void utf8_arguments(int& argc, char**& argv) {
#ifdef _WIN32
    static std::vector<std::string> text;
    static std::vector<char*> pointers;
    int n = 0;
    wchar_t** wide = CommandLineToArgvW(GetCommandLineW(), &n);
    if (!wide) return;
    text.clear();
    for (int i = 0; i < n; ++i) {
        const int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, nullptr, 0, nullptr, nullptr);
        std::string one(size > 0 ? size - 1 : 0, '\0');
        if (size > 1) WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, one.data(), size, nullptr, nullptr);
        text.push_back(std::move(one));
    }
    LocalFree(wide);
    pointers.clear();
    for (auto& one : text) pointers.push_back(one.data());
    pointers.push_back(nullptr);
    argc = n;
    argv = pointers.data();
#else
    (void)argc; (void)argv;
#endif
}

void worker_thread_started() {
#ifdef _WIN32
    ULONG reserve = 64 * 1024;
    SetThreadStackGuarantee(&reserve);
#endif
}

} // namespace importer::diag

# test_wndproc_exception.ps1 (2026-12-23, importer 2.0.1): evidence on real Windows for the 2.0 repair crash. A window built
# with the importer's compiler and flags throws, from its window procedure, the exception importer 2.0 threw on the
# repair preview (nlohmann out_of_range: key 'profile' not found -- here a std::out_of_range with that text).
#   unguarded (2.0's dispatch): the process must end by itself, with no window left -- what the user saw
#   guarded (2.0.1's dispatch): the exception is caught, the window keeps running and exits with code 42 when told
#   pwsh ./tools/romimport/native/test_wndproc_exception.ps1
$ErrorActionPreference = 'Stop'
$src = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$cxx = "$src/toolchain/llvm-mingw/bin/x86_64-w64-mingw32-clang++.exe"
$dir = Join-Path $env:RUNNER_TEMP 'wndproc-test'
New-Item -ItemType Directory -Force $dir | Out-Null
$code = @'
#include <windows.h>
#include <stdexcept>
#ifndef GUARDED
#define GUARDED 0
#endif
static LRESULT handle(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_APP + 1) throw std::out_of_range("[json.exception.out_of_range.403] key 'profile' not found");
    if (m == WM_APP + 2) { PostQuitMessage(42); return 0; }
    return DefWindowProcW(h, m, w, l);
}
static LRESULT CALLBACK dispatch(HWND h, UINT m, WPARAM w, LPARAM l) {
#if GUARDED
    try { return handle(h, m, w, l); } catch (...) { PostMessageW(h, WM_APP + 2, 0, 0); return 0; }
#else
    return handle(h, m, w, l);
#endif
}
int WINAPI wWinMain(HINSTANCE i, HINSTANCE, PWSTR, int) {
    WNDCLASSEXW k{ sizeof(k) }; k.lpfnWndProc = dispatch; k.hInstance = i; k.lpszClassName = L"unm_wndproc_test";
    RegisterClassExW(&k);
    HWND h = CreateWindowExW(0, k.lpszClassName, L"t", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, i, nullptr);
    PostMessageW(h, WM_APP + 1, 0, 0);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return int(msg.wParam);
}
'@
Set-Content -LiteralPath "$dir/w.cpp" -Value $code -Encoding ascii
$lines = @()
foreach ($guarded in 0, 1) {
    $exe = "$dir/w$guarded.exe"
    & $cxx -std=c++20 -O2 -static -municode -mwindows "-DGUARDED=$guarded" "$dir/w.cpp" -o $exe
    if ($LASTEXITCODE) { throw 'compile failed' }
    $p = Start-Process -FilePath $exe -PassThru
    $ended = $p.WaitForExit(15000)
    if (-not $ended) { $p.Kill(); $lines += "guarded=$guarded`: still running after 15 s (exception swallowed)" }
    else { $lines += ('guarded={0}: process ended by itself, exit code 0x{1:X8}' -f $guarded, $p.ExitCode) }
    if ($guarded -eq 0) { $unguarded = @{ ended = $ended; code = $(if ($ended) { $p.ExitCode } else { $null }) } }
    else { $guard = @{ ended = $ended; code = $(if ($ended) { $p.ExitCode } else { $null }) } }
}
$lines
$ok = $unguarded.ended -and $unguarded.code -ne 42 -and $guard.ended -and $guard.code -eq 42
$summary = if ($ok) { 'WndProc exception: unguarded window (2.0) terminates by itself; guarded window (2.0.1) survives -- confirmed' }
           else { 'WndProc exception: behaviour differs from the 2.0 crash hypothesis (see lines above)' }
$summary
if ($env:GITHUB_STEP_SUMMARY) { "### $summary" >> $env:GITHUB_STEP_SUMMARY; $lines | ForEach-Object { "- $_" >> $env:GITHUB_STEP_SUMMARY } }
# Evidence, not a gate: the result is reported either way; only a guarded window that does not survive fails the build.
if (-not ($guard.ended -and $guard.code -eq 42)) { throw 'The guarded window did not survive an exception in its window procedure.' }

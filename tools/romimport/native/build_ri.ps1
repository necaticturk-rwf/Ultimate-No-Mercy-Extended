# build_ri.ps1 (phase3, 2026-11-19): builds ri_cli.exe -- the ROM importer's steps (exe\WWFNoMercyRecomp\src\romimport) with a
# command-line driver, for the checks against the Python reference. The game builds the same sources in (CMakeLists.txt).
# WindowsPortable also builds the standalone Windows GUI with the pinned LLVM-MinGW toolchain.
#   .\tools\romimport\native\build_ri.ps1 [-Out <folder>] [-Debug] [-WindowsPortable]
param([string]$Out = '', [switch]$Debug, [switch]$WindowsPortable)
$ErrorActionPreference = 'Stop'
$src = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$cc = 'clang'
$cxx = 'clang++'
$linkFlags = @()
if ($WindowsPortable) {
    $cc = "$src/toolchain/llvm-mingw/bin/x86_64-w64-mingw32-clang.exe"
    $cxx = "$src/toolchain/llvm-mingw/bin/x86_64-w64-mingw32-clang++.exe"
    $linkFlags = @('-static')
}
if (-not $Out) { $Out = Join-Path $src 'scratch\ri' }
if ($WindowsPortable -and (Test-Path -LiteralPath $Out)) { throw 'Use a new output directory for WindowsPortable.' }
New-Item -ItemType Directory -Force $Out | Out-Null
$ri = "$src\exe\WWFNoMercyRecomp\src\romimport"
$tp = "$src\exe\WWFNoMercyRecomp\lib\N64ModernRuntime\thirdparty"
$opt = @(if ($Debug) { '-O0'; '-g' } else { '-O2' })
$objs = @()
# miniz (C), once; its export header is made by CMake in the game's build: a plain one here
Set-Content -Encoding ascii (Join-Path $Out 'miniz_export.h') "#pragma once`n#define MINIZ_EXPORT"
foreach ($m in Get-ChildItem "$tp\miniz\miniz*.c") {
    $mz = Join-Path $Out ($m.BaseName + '.o')
    if (-not (Test-Path $mz)) {
        & $cc -c @opt "-I$tp\miniz" "-I$Out" $m.FullName -o $mz
        if ($LASTEXITCODE) { throw 'miniz failed' }
    }
    $objs += $mz
}
# Pillow's median cut (C, its own code: src\main\pillow_mediancut), for the first start's stage sets the pack builder shares
$pm = "$src\exe\WWFNoMercyRecomp\src\main\pillow_mediancut"
foreach ($m in Get-ChildItem "$pm\*.c") {
    $po = Join-Path $Out ('pm_' + $m.BaseName + '.o')
    if (-not (Test-Path $po) -or (Get-Item $po).LastWriteTime -lt $m.LastWriteTime) {
        & $cc -c @opt "-I$pm" $m.FullName -o $po
        if ($LASTEXITCODE) { throw "compile failed: $($m.Name)" }
    }
    $objs += $po
}
# (src\main\arcade_firstrun_stages.cpp: the game's ten arenas' stage sets, which the pack builder ri_wmarenas uses too)
$cpps = @(Get-ChildItem "$ri\*.cpp" | ForEach-Object { $_.FullName }) +
    @("$src\exe\WWFNoMercyRecomp\src\main\arcade_firstrun_stages.cpp", "$PSScriptRoot\ri_cli.cpp",
      "$PSScriptRoot\saturday_night_model.cpp", "$PSScriptRoot\monday_night_raw_rom.cpp", "$PSScriptRoot\ecw_house_party_rom.cpp",
      "$PSScriptRoot\ecw_arenas.cpp", "$PSScriptRoot\arena_install.cpp", "$PSScriptRoot\roster_import.cpp", "$PSScriptRoot\roster_polish.cpp")
foreach ($c in $cpps) {
    $o = Join-Path $Out ([IO.Path]::GetFileNameWithoutExtension($c) + '.o')
    if ((Test-Path $o) -and (Get-Item $o).LastWriteTime -gt (Get-Item $c).LastWriteTime -and
        -not (@(Get-ChildItem "$ri\*.h") + @(Get-ChildItem "$ri\*.inc") + @(Get-ChildItem "$PSScriptRoot\*.inc") + @(Get-ChildItem "$PSScriptRoot\*.h") + @(Get-ChildItem "$src\mod\nameplates\*.h") | Where-Object { $_.LastWriteTime -gt (Get-Item $o).LastWriteTime })) { $objs += $o; continue }
    & $cxx -c -std=c++20 @opt -ffp-contract=off "-I$ri" "-I$tp" "-I$tp\miniz" "-I$Out" $c -o $o
    if ($LASTEXITCODE) { throw "compile failed: $c" }
    $objs += $o
}
# Compile the hook first so the installer can authenticate both sidecars.
$plates = "$src\mod\nameplates"
$nrm = Join-Path $Out 'unm_plates.nrm'
$dll = Join-Path $Out 'unm_plates.dll'
& python "$plates\build_hook.py" $nrm
if ($LASTEXITCODE) { throw 'nameplate hook failed' }
& $cxx -std=c++20 @opt @linkFlags -shared "-I$tp\..\N64Recomp\include" "-I$tp" "-I$ri" `
    "$plates\runtime.cpp" "$Out\ri_core.o" -o $dll
if ($LASTEXITCODE) { throw 'nameplate DLL failed' }
$hashes = foreach ($ext in 'nrm','dll') {
    $hash = (Get-FileHash -LiteralPath "$Out\unm_plates.$ext" -Algorithm SHA256).Hash.ToLowerInvariant()
    '#define PLATE_' + $ext.ToUpperInvariant() + ' "' + $hash + '"'
}
Set-Content -Encoding ascii -LiteralPath "$Out\plate_hashes.h" -Value $hashes
& $cxx -c -std=c++20 @opt "-I$ri" "-I$tp" "-I$Out" "$PSScriptRoot\nameplate_install.cpp" -o "$Out\nameplate_install.o"
if ($LASTEXITCODE) { throw 'nameplate installer failed' }
$objs += "$Out\nameplate_install.o"
& $cxx @opt @linkFlags @objs -o (Join-Path $Out 'ri_cli.exe')
if ($LASTEXITCODE) { throw 'link failed' }
"built $(Join-Path $Out 'ri_cli.exe')"
if ($WindowsPortable) {
    $ui = Join-Path $Out 'importer_window.o'
    & $cxx -c -std=c++20 @opt "-I$ri" "-I$tp" "$PSScriptRoot\importer_window.cpp" -o $ui
    if ($LASTEXITCODE) { throw 'compile failed: importer_window.cpp' }
    $common = @($objs | Where-Object { (Split-Path $_ -Leaf) -ne 'ri_cli.o' })
    & $cxx @opt @linkFlags -municode -mwindows @common $ui -lcomctl32 -lole32 -luuid -luxtheme -lshell32 `
        -o (Join-Path $Out 'Ultimate No Mercy Importer.exe')
    if ($LASTEXITCODE) { throw 'link failed: Ultimate No Mercy Importer.exe' }
    "built $(Join-Path $Out 'Ultimate No Mercy Importer.exe')"
}

# Build only the ROM reader and its synthetic tests for Windows x64.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../../..").Path
$bin = Join-Path $root 'toolchain/llvm-mingw/bin'
$cc = Join-Path $bin 'x86_64-w64-mingw32-clang.exe'
$cxx = Join-Path $bin 'x86_64-w64-mingw32-clang++.exe'
$port = Join-Path $root 'exe/WWFNoMercyRecomp'
$ri = Join-Path $port 'src/romimport'
$thirdParty = Join-Path $port 'lib/N64ModernRuntime/thirdparty'
$miniz = Join-Path $thirdParty 'miniz'
$temp = Join-Path ([IO.Path]::GetTempPath()) ("unm-pilot-test-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    Set-Content -Encoding ascii -LiteralPath "$temp/miniz_export.h" -Value @('#pragma once', '#define MINIZ_EXPORT')
    $objects = foreach ($file in Get-ChildItem -LiteralPath $miniz -Filter 'miniz*.c') {
        $object = Join-Path $temp ($file.BaseName + '.o')
        & $cc -O1 "-I$miniz" "-I$temp" -c $file.FullName -o $object
        if ($LASTEXITCODE) { throw "Could not compile $($file.Name)." }
        $object
    }
    $sources = @('ri_saturdaynight', 'ri_roms', 'ri_core', 'ri_wmroster', 'ri_mips', 'ri_wmmoves',
        'ri_images', 'ri_data', 'ri_json', 'vcdiff') | ForEach-Object { Join-Path $ri "$_.cpp" }
    $exe = Join-Path $temp 'saturday_night_test.exe'
    & $cxx -O1 -std=c++20 -ffp-contract=off -static "-I$ri" "-I$thirdParty" "-I$miniz" "-I$temp" `
        "$PSScriptRoot/saturday_night_test.cpp" @sources @objects -o $exe
    if ($LASTEXITCODE) { throw 'Could not build the Saturday Night tests.' }
    & $exe "$temp/fixture"
    if ($LASTEXITCODE) { throw 'Saturday Night synthetic test failed.' }
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force
}

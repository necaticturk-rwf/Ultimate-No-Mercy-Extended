# Windows x64 build tools in the locations expected by the repository's PowerShell scripts.
param([switch]$CompilerOnly)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
if (-not $IsWindows -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
    throw 'The build toolchain requires Windows x64 and PowerShell 7.'
}

$root = (Resolve-Path "$PSScriptRoot/../..").Path
$port = Join-Path $root 'exe/WWFNoMercyRecomp'
$toolchain = Join-Path $root 'toolchain'
$temp = Join-Path "$root/scratch" ("unm-tools-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temp | Out-Null

function Install-Archive($Url, $Sha256, $Destination, $Entry, $RequiredFile) {
    if (Test-Path -LiteralPath $Destination) { throw "Tool destination already exists: $Destination" }
    $archive = Join-Path $temp 'package.zip'
    $expanded = Join-Path $temp 'expanded'
    Invoke-WebRequest -Uri $Url -OutFile $archive -MaximumRetryCount 2
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $Sha256) {
        throw "SHA-256 mismatch: $Url"
    }
    Expand-Archive -LiteralPath $archive -DestinationPath $expanded
    $source = if ($Entry) { Join-Path $expanded $Entry } else { $expanded }
    if (-not (Test-Path -LiteralPath (Join-Path $source $RequiredFile) -PathType Leaf)) {
        throw "Missing $RequiredFile in the verified archive: $Url"
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $Destination) -Force | Out-Null
    Move-Item -LiteralPath $source -Destination $Destination
    if (Test-Path -LiteralPath $expanded) { Remove-Item -LiteralPath $expanded -Recurse -Force }
    Remove-Item -LiteralPath $archive -Force
}

try {
    # Windows/UCRT archive digest from the llvm-mingw release.
    Install-Archive 'https://github.com/mstorsjo/llvm-mingw/releases/download/20251104/llvm-mingw-20251104-ucrt-x86_64.zip' `
        '171b298f46fa4b5653dc7b01cc5e709caca645991be8e1b0724466c4a282a1ac' `
        "$toolchain/llvm-mingw" 'llvm-mingw-20251104-ucrt-x86_64' 'bin/x86_64-w64-mingw32-clang++.exe'
    if ($CompilerOnly) { return }

    Install-Archive 'https://ziglang.org/download/0.13.0/zig-windows-x86_64-0.13.0.zip' `
        'd859994725ef9402381e557c60bb57497215682e355204d754ee3df75ee3c158' `
        "$toolchain/zig" 'zig-windows-x86_64-0.13.0' 'zig.exe'
    Install-Archive 'https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-windows-x86_64.zip' `
        'd163cd3ab4959b0a53fa8988f2ddbd2e6c501658201e6a154386bad9dbe4f836' `
        "$toolchain/cmake" 'cmake-3.31.6-windows-x86_64' 'bin/cmake.exe'
    Install-Archive 'https://github.com/ninja-build/ninja/releases/download/v1.12.1/ninja-win.zip' `
        'f550fec705b6d6ff58f2db3c374c2277a37691678d6aba463adcbb129108467a' `
        "$toolchain/ninja" '' 'ninja.exe'
    Install-Archive 'https://github.com/libsdl-org/SDL/releases/download/release-2.30.3/SDL2-devel-2.30.3-VC.zip' `
        '89999a6f3dc8f5e4fb03aaea6b4ad01747d9a81690f9f9a0674806e750483a38' `
        "$port/third_party/sdl2-src" 'SDL2-2.30.3' 'lib/x64/SDL2.dll'
    Install-Archive 'https://codeload.github.com/microsoft/DirectX-Headers/zip/48a762973271c5a75869946bf1fdbc489a628a5c' `
        'e8427c86861e50acda2fe8d7d84b6787e98bf3544fb0202c11e606bf8601a323' `
        "$toolchain/mingw/DirectX-Headers" 'DirectX-Headers-48a762973271c5a75869946bf1fdbc489a628a5c' 'include/directx/d3d12.h'
    Install-Archive 'https://www.nasm.us/pub/nasm/releasebuilds/2.16.03/win64/nasm-2.16.03-win64.zip' `
        '3ee4782247bcb874378d02f7eab4e294a84d3d15f3f6ee2de2f47a46aa7226e6' `
        "$port/tools/ffmpeg_build/nasm" 'nasm-2.16.03' 'nasm.exe'
    Install-Archive 'https://codeload.github.com/mesonbuild/meson/zip/082917b40c8416bde925c64d22a2e60b2c059120' `
        'ed34c267b3689b184613c4ac46dfbbcee6fa0c85711343bd32a089861e8056f4' `
        "$port/tools/ffmpeg_build/meson" 'meson-082917b40c8416bde925c64d22a2e60b2c059120' 'meson.py'

    python -c "import struct, sys; sys.exit(0 if sys.version_info[:2] == (3, 10) and struct.calcsize('P') == 8 else 1)"
    if ($LASTEXITCODE) { throw 'Use the workflow-managed CPython 3.10 x64.' }
    python -m venv "$toolchain/python"
    if ($LASTEXITCODE) { throw 'Could not create the build Python environment.' }
    $requirements = Join-Path $temp 'requirements.txt'
    'numpy==1.26.4 --hash=sha256:b97fe8060236edf3662adfc2c633f56a08ae30560c56310562cb4f95500022d5' |
        Set-Content -LiteralPath $requirements -Encoding ascii
    & "$toolchain/python/Scripts/python.exe" -m pip --disable-pip-version-check install --only-binary=:all: --no-deps --require-hashes -r $requirements
    if ($LASTEXITCODE) { throw 'NumPy installation failed.' }
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force
}

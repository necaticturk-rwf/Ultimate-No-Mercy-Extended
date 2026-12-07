# Private Windows runner entry point. Build in a disposable checkout and copy out only the audited ZIP and its checksum.
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') { throw 'Use a Windows x64 release runner.' }
if (-not $env:UNM_PRIVATE -or -not (Test-Path -LiteralPath $env:UNM_PRIVATE -PathType Container)) {
    throw 'UNM_PRIVATE must name the authorized local v0.87.0 build inputs on this runner. See docs/WINDOWS_CI.md.'
}

$source = (Resolve-Path "$PSScriptRoot/../..").Path
$private = (Resolve-Path -LiteralPath $env:UNM_PRIVATE).Path
$player = Join-Path $private 'release-inputs/v0.87.0'
$port = 'exe/WWFNoMercyRecomp'
$stockRom = 'roms/WWF No Mercy (USA) (Rev 1).z64'
$sixRom = 'six-engine/NoMercySix/nomercy.z64'
$rsp = "$port/rsp/nomercy_audio.cpp"
$sixDb = 'six-engine/work/db.pkl'
$knownSixSha = '6b4ff404b2505772fbab591e901ab96cc4891dd8'
$inputs = [ordered]@{
    $stockRom = "$private/$stockRom"
    "$port/RecompiledFuncs" = "$private/generated/$port/RecompiledFuncs"
    'mod/build/content.bin' = "$player/mod/build/content.bin"
    'mod/build/wmport.bin' = "$player/mod/build/wmport.bin"
}
foreach ($generated in $sixRom, $rsp, $sixDb) {
    if (Test-Path -LiteralPath "$private/generated/$generated" -PathType Leaf) {
        $inputs[$generated] = "$private/generated/$generated"
    }
}
foreach ($line in Get-Content -LiteralPath "$source/tools/layout/private_links.txt") {
    if ($line -match '^file\s+\|\s+(mod/src/\S+\.h)\s+\|') {
        $header = $Matches[1]
        $inputs[$header] = "$player/$header"
    }
}
$missing = @($inputs.Keys | Where-Object { -not (Test-Path -LiteralPath $inputs[$_]) })
foreach ($required in 'generated/mod/src', 'editor/data/aliases.json', 'editor/data/builtin_roster.json') {
    if (-not (Test-Path -LiteralPath "$private/$required")) { $missing += "UNM_PRIVATE/$required" }
}
if ($missing.Count) { throw ("Incomplete local release inputs: " + ($missing -join ', ')) }
if (-not (Get-ChildItem -LiteralPath $inputs["$port/RecompiledFuncs"] -Filter '*.c' -File | Select-Object -First 1)) {
    throw 'RecompiledFuncs needs the generated and repaired C files for v0.87.0.'
}
if ((Get-FileHash -LiteralPath $inputs[$stockRom] -Algorithm SHA1).Hash -ne '91cee3d096f4a76644d8b35b9aead6448909abd1') {
    throw 'The stock ROM must match No Mercy USA Rev 1 in big-endian order.'
}
if ($inputs.Contains($sixRom) -and (Get-FileHash -LiteralPath $inputs[$sixRom] -Algorithm SHA1).Hash -ne $knownSixSha) {
    throw 'The supplied six-man ROM does not match the pinned release build fingerprint.'
}

git -C $source merge-base --is-ancestor 7d2809d550102165414fc67d18c741c4822b5d3b HEAD
if ($LASTEXITCODE) { throw 'Release builds require the verified v0.87.0 upstream baseline in the Git history.' }
$outDir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
if (Test-Path -LiteralPath $outDir) { throw "Choose a new artifact directory: $outDir" }
$tempRoot = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { [IO.Path]::GetTempPath() }
$work = Join-Path $tempRoot ("unm-build-" + [guid]::NewGuid().ToString('N').Substring(0, 10))
$tree = Join-Path $work 'src'
New-Item -ItemType Directory -Path $tree | Out-Null

try {
    $archive = Join-Path $work 'source.tar'
    git -C $source archive --format=tar --output $archive HEAD
    if ($LASTEXITCODE) { throw 'Could not prepare the isolated release checkout.' }
    tar.exe -xf $archive -C $tree
    if ($LASTEXITCODE) { throw 'Could not extract the isolated release checkout.' }

    foreach ($path in $inputs.Keys) {
        $dest = Join-Path $tree $path
        if (Test-Path -LiteralPath $dest) { throw "Build input would overwrite source at $path" }
        New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
        Copy-Item -LiteralPath $inputs[$path] -Destination $dest -Recurse
    }
    $env:UNM_PRIVATE = $private
    & "$tree/tools/ci/setup-windows.ps1"
    . "$tree/toolchain/env.ps1"
    if (-not $inputs.Contains($sixRom)) {
        python "$tree/tools/firstrun/make_six_rom.py" "$tree/$stockRom" "$tree/$sixRom"
        if ($LASTEXITCODE) { throw 'Six-man runtime ROM generation failed.' }
        if ((Get-FileHash -LiteralPath "$tree/$sixRom" -Algorithm SHA1).Hash -ne $knownSixSha) {
            throw "The generated runtime ROM differs from the historical release build input. Supply the reviewed generated/$sixRom."
        }
    }

    $modToolBuild = Join-Path $work 'modtool'
    $cc = Join-Path $tree 'toolchain/llvm-mingw/bin/x86_64-w64-mingw32-clang.exe'
    $cxx = Join-Path $tree 'toolchain/llvm-mingw/bin/x86_64-w64-mingw32-clang++.exe'
    cmake -S "$tree/libs/N64Recomp" -B $modToolBuild -G Ninja -DCMAKE_BUILD_TYPE=Release `
        "-DCMAKE_C_COMPILER=$cc" "-DCMAKE_CXX_COMPILER=$cxx" -DCMAKE_EXE_LINKER_FLAGS=-static
    if ($LASTEXITCODE) { throw 'RecompModTool configure failed.' }
    $targets = @('RecompModTool')
    if (-not $inputs.Contains($rsp)) { $targets += 'RSPRecomp' }
    cmake --build $modToolBuild --target @targets
    if ($LASTEXITCODE) { throw 'Recompilation tool build failed.' }
    New-Item -ItemType Directory -Path "$tree/toolchain/bin" | Out-Null
    Copy-Item -LiteralPath "$modToolBuild/RecompModTool.exe" -Destination "$tree/toolchain/bin/RecompModTool.exe"
    if (-not $inputs.Contains($rsp)) {
        Copy-Item -LiteralPath "$tree/$stockRom" -Destination "$tree/$port/nomercy.z64"
        & "$modToolBuild/RSPRecomp.exe" "$tree/$port/rsp/nomercy_audio.toml"
        if ($LASTEXITCODE -or -not (Test-Path -LiteralPath "$tree/$rsp" -PathType Leaf) -or
            (Get-Item -LiteralPath "$tree/$rsp").Length -eq 0) { throw 'RSP audio recompilation failed.' }
    }
    if (-not $inputs.Contains($sixDb)) {
        Push-Location "$tree/six-engine/work"
        try {
            python db.py
            if ($LASTEXITCODE -or -not (Test-Path -LiteralPath "$tree/$sixDb" -PathType Leaf)) {
                throw 'The six-engine symbol database generator failed.'
            }
        } finally { Pop-Location }
    }

    & "$tree/$port/tools/ffmpeg_build/build_ffmpeg.ps1"
    if ($LASTEXITCODE) { throw 'FFmpeg and dav1d build failed.' }
    & "$tree/build_mod.ps1"
    if (-not (Test-Path -LiteralPath "$tree/mod/build/mod_six/nomercy_arcade.nrm" -PathType Leaf)) {
        throw 'The arcade mod build did not produce its NRM.'
    }
    & "$tree/build_exe.ps1"
    if ($LASTEXITCODE -or -not (Test-Path -LiteralPath "$tree/exe/build/Ultimate No Mercy.exe" -PathType Leaf)) {
        throw 'The Windows x64 game build failed.'
    }

    $auditRoms = @("$tree/$sixRom") + @(
        Get-ChildItem -LiteralPath "$private/roms" -Recurse -File |
            Where-Object { $_.Extension -in '.z64', '.n64', '.v64', '.zip', '.xdelta' } |
            ForEach-Object { $_.FullName }
    )
    $package = Join-Path $work 'release/Ultimate-No-Mercy-Extended-Windows-x64'
    & "$tree/tools/release/make_package.ps1" -Out $package -AuditRom $auditRoms
    if ($LASTEXITCODE -or -not (Test-Path -LiteralPath "$package.zip" -PathType Leaf) -or
        -not (Select-String -LiteralPath "$package.audit.txt" -Pattern '^RESULT: CLEAN$' -Quiet)) {
        throw 'No audited portable ZIP was produced.'
    }

    New-Item -ItemType Directory -Path $outDir | Out-Null
    $zip = Copy-Item -LiteralPath "$package.zip" -Destination $outDir -PassThru
    $sha = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$sha  $($zip.Name)" | Set-Content -Encoding ascii -LiteralPath "$($zip.FullName).sha256"
    Write-Host "Audited portable package: $($zip.Name)"
} finally {
    # The runner's source inputs were only read. The staging tree holds private build products, so remove it.
    Remove-Item -LiteralPath $work -Recurse -Force
}

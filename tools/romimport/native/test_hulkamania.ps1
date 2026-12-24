param([Parameter(Mandatory)][string]$Importer)
# ROM-free checks for the Hulkamania 64 Beta 2 selective source: a matching header with the wrong fingerprint, in
# every N64 byte order, a truncated file and an external ROM path must all be refused without writing anything.
$ErrorActionPreference = 'Stop'
$fixture = Join-Path ([IO.Path]::GetTempPath()) ('unm-hulk-' + [guid]::NewGuid())

function Invoke-Cli([string[]]$Arguments, [string]$Name) {
    $out = Join-Path $fixture "$Name.out"
    $err = Join-Path $fixture "$Name.err"
    $quoted = $Arguments | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }
    $process = Start-Process -FilePath $Importer -ArgumentList $quoted -Wait -PassThru -NoNewWindow `
        -RedirectStandardOutput $out -RedirectStandardError $err
    [pscustomobject]@{ Code = $process.ExitCode; Out = (Get-Content -Raw $out); Err = (Get-Content -Raw $err) }
}

function Assert-Untouched {
    foreach ($leaf in 'wrestlers', 'arenas', 'select_pages.json', 'import-reports') {
        if (Test-Path (Join-Path $fixture $leaf)) { throw "A refused Hulkamania step wrote $leaf." }
    }
}

try {
    $roms = Join-Path $fixture 'roms'
    New-Item -ItemType Directory -Path $roms | Out-Null
    New-Item -ItemType File -Path (Join-Path $fixture 'Ultimate No Mercy.exe') | Out-Null
    $header = [byte[]]::new(64)
    ([byte[]](0x80, 0x37, 0x12, 0x40)).CopyTo($header, 0)
    [Text.Encoding]::ASCII.GetBytes('HULKAMANIA 64 BETA 2').CopyTo($header, 0x20)

    # The same header as .z64 (big-endian), .v64 (byte-swapped) and .n64 (word-swapped).
    $v64 = [byte[]]::new(64); $n64 = [byte[]]::new(64)
    for ($i = 0; $i -lt 64; $i += 2) { $v64[$i] = $header[$i + 1]; $v64[$i + 1] = $header[$i] }
    for ($i = 0; $i -lt 64; $i += 4) { for ($k = 0; $k -lt 4; $k++) { $n64[$i + $k] = $header[$i + 3 - $k] } }
    $variants = @{ 'wrong-version.z64' = $header; 'wrong-version.v64' = $v64; 'wrong-version.n64' = $n64 }
    foreach ($name in $variants.Keys) {
        Get-ChildItem $roms | Remove-Item -Force
        [IO.File]::WriteAllBytes((Join-Path $roms $name), $variants[$name])
        $scan = Invoke-Cli @('roster-scan', $fixture) "scan-$name"
        $result = $scan.Out | ConvertFrom-Json
        if ($scan.Code -ne 1 -or $result.ready -or $result.wrestlers.Count -ne 0 -or $result.arenas.Count -ne 0 -or
            $result.message -notlike '*Hulkamania 64*Beta 2*') {
            throw "The roster scanner accepted a Hulkamania header with the wrong fingerprint ($name)."
        }
        Assert-Untouched
    }

    # A truncated file is ignored, not reported as a Hulkamania ROM.
    Get-ChildItem $roms | Remove-Item -Force
    [IO.File]::WriteAllBytes((Join-Path $roms 'truncated.z64'), [byte[]](0x80, 0x37))
    $scan = Invoke-Cli @('roster-scan', $fixture) 'scan-truncated'
    if ($scan.Code -ne 1 -or ($scan.Out | ConvertFrom-Json).message -like '*Hulkamania*') {
        throw 'A truncated file was treated as a Hulkamania ROM.'
    }

    # The catalog command refuses a wrong file and a folder without the exact ROM.
    $wrong = Join-Path $fixture 'outside.z64'
    [IO.File]::WriteAllBytes($wrong, $header)
    $catalog = Invoke-Cli @('hulkamania-scan', $wrong) 'catalog-file'
    if ($catalog.Code -eq 0 -or $catalog.Err -notlike '*verified Hulkamania 64*') { throw 'hulkamania-scan accepted a wrong file.' }
    $catalog = Invoke-Cli @('hulkamania-scan', $roms) 'catalog-folder'
    if ($catalog.Code -eq 0 -or $catalog.Err -notlike '*Hulkamania 64*') { throw 'hulkamania-scan accepted a folder without the ROM.' }

    # An external ROM path is checked by fingerprint before anything else happens.
    $import = Invoke-Cli @('roster-import', $fixture, '--rom', $wrong, 'hulkamania64_beta2_0002') 'import-external'
    if ($import.Code -eq 0 -or $import.Err -notlike '*SHA-256*') { throw 'An external ROM with the wrong fingerprint was accepted.' }
    Assert-Untouched

    # An empty selection never reaches the selective source, and an unknown arena ID is refused.
    $import = Invoke-Cli @('roster-import', $fixture, '--arena', 'hulkamania64_beta2_arena_05') 'import-arena'
    if ($import.Code -eq 0) { throw 'An arena import without its source ROM succeeded.' }
    Assert-Untouched

    # (2026-12-22) The existing-installation repair needs the verified ROM: without it, or with a wrong external file, it
    # is refused before any backup or wrestler file is written, and an installed folder is left as it was.
    $installed = Join-Path $fixture 'wrestlers/Other/Hulkamania 64/hulkamania64_beta2_0d14'
    New-Item -ItemType Directory -Path $installed | Out-Null
    $record = '{"id": "hulkamania64_beta2_0d14", "name": "JUNK YARD DOG", "moveset": "00", "source": {"game": "Hulkamania 64 - Beta 2 Release", "code": "0x0D14"}}'
    [IO.File]::WriteAllText((Join-Path $installed 'wrestler.json'), $record)
    $before = (Get-FileHash -LiteralPath (Join-Path $installed 'wrestler.json')).Hash
    foreach ($case in @(@('hulkamania-repair-preview', $fixture), @('hulkamania-repair-preview', $fixture, '--rom', $wrong))) {
        $repair = Invoke-Cli $case ('repair-' + $case.Count)
        if ($repair.Code -eq 0 -or $repair.Err -notlike '*Hulkamania 64*') { throw 'The Hulkamania repair ran without the verified ROM.' }
    }
    if ((Get-FileHash -LiteralPath (Join-Path $installed 'wrestler.json')).Hash -ne $before -or
        (Test-Path (Join-Path $fixture '.unm-roster-polish-backups'))) { throw 'A refused Hulkamania repair wrote files.' }
    'Hulkamania 64 Beta 2: wrong fingerprints, byte orders, truncation and external paths were refused without writes.'
} finally {
    Remove-Item -LiteralPath $fixture -Recurse -Force
}

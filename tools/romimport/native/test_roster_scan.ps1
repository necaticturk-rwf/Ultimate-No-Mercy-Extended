param([Parameter(Mandatory)][string]$Importer)
$ErrorActionPreference = 'Stop'
$fixture = Join-Path ([IO.Path]::GetTempPath()) ('unm-scan-' + [guid]::NewGuid())
try {
    $roms = Join-Path $fixture 'roms'
    New-Item -ItemType Directory -Path $roms | Out-Null
    New-Item -ItemType File -Path (Join-Path $fixture 'Ultimate No Mercy.exe') | Out-Null
    $header = [byte[]]::new(64)
    $magic = [byte[]](0x80, 0x37, 0x12, 0x40)
    $magic.CopyTo($header, 0)
    [Text.Encoding]::ASCII.GetBytes('Monday Night RAW').CopyTo($header, 0x20)
    [IO.File]::WriteAllBytes((Join-Path $roms 'wrong-version.z64'), $header)
    $scan = Start-Process -FilePath $Importer -ArgumentList 'roster-scan', ('"' + $fixture + '"') -Wait -PassThru `
        -NoNewWindow -RedirectStandardOutput (Join-Path $fixture 'scan.json')
    $result = Get-Content -Raw (Join-Path $fixture 'scan.json') | ConvertFrom-Json
    if ($scan.ExitCode -ne 1 -or $result.ready -or $result.sources.Count -ne 0 -or
        $result.wrestlers.Count -ne 0 -or $result.message -notlike '*Monday Night Raw*1.1*') {
        throw 'The roster scanner accepted a Monday Night Raw header without the exact fingerprint.'
    }
    if (Test-Path (Join-Path $fixture 'wrestlers')) { throw 'A scan wrote to the roster.' }
    [Array]::Clear($header, 0x20, 20)
    [Text.Encoding]::ASCII.GetBytes('ECW House Party SK').CopyTo($header, 0x20)
    [IO.File]::WriteAllBytes((Join-Path $roms 'wrong-version.z64'), $header)
    $scan = Start-Process -FilePath $Importer -ArgumentList 'roster-scan', ('"' + $fixture + '"') -Wait -PassThru `
        -NoNewWindow -RedirectStandardOutput (Join-Path $fixture 'scan.json')
    $result = Get-Content -Raw (Join-Path $fixture 'scan.json') | ConvertFrom-Json
    if ($scan.ExitCode -ne 1 -or $result.ready -or $result.sources.Count -ne 0 -or
        $result.wrestlers.Count -ne 0 -or $result.message -notlike '*ECW House Party SK*v1.2*') {
        throw 'The roster scanner accepted a matching ECW header with the wrong fingerprint.'
    }
    if (Test-Path (Join-Path $fixture 'wrestlers')) { throw 'An ECW scan wrote to the roster.' }
    foreach ($operation in 'arena-scan','arena-import') {
        $log = Join-Path $fixture ($operation + '.txt')
        $check = Start-Process -FilePath $Importer -ArgumentList $operation, ('"' + $fixture + '"'), '--all', '--confirm' `
            -NoNewWindow -Wait -PassThru -RedirectStandardError $log
        if ($check.ExitCode -ne 1 -or -not (Select-String -LiteralPath $log -Quiet -Pattern 'ECW House Party')) {
            throw "$operation did not reject an unverified ECW ROM."
        }
    }
    foreach ($name in 'wrestlers','arenas','.unm-arena-history','select_pages.json') {
        if (Test-Path (Join-Path $fixture $name)) { throw "Invalid arena input changed $name." }
    }
    'Both matching headers with the wrong fingerprints were rejected.'
} finally {
    Remove-Item -LiteralPath $fixture -Recurse -Force
}

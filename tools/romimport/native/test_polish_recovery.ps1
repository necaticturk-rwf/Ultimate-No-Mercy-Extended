# Exercise the shipped Windows CLI with a ROM-free interrupted write.
param([Parameter(Mandatory)][string]$Importer)
$ErrorActionPreference = 'Stop'
$Importer = (Resolve-Path -LiteralPath $Importer).Path
$game = Join-Path ([IO.Path]::GetTempPath()) ("unm-polish-test-" + [guid]::NewGuid())
$journal = Join-Path $game '.unm-saturday-night-backups/interrupted'
$wrestler = Join-Path $game 'wrestlers/Fixture'
New-Item -ItemType Directory -Path $journal, $wrestler | Out-Null
try {
    New-Item -ItemType File -Path "$game/Ultimate No Mercy.exe" | Out-Null
    Set-Content -NoNewline -LiteralPath "$journal/0.before" 'original'
    Set-Content -NoNewline -LiteralPath "$journal/0.after" 'installed'
    Set-Content -NoNewline -LiteralPath "$journal/1.after" 'new animation'
    Copy-Item -LiteralPath "$journal/0.after" -Destination "$wrestler/moves.json"
    Copy-Item -LiteralPath "$journal/1.after" -Destination "$wrestler/new.bin"
    Set-Content -NoNewline -LiteralPath "$wrestler/untouched.json" 'user-edit'
    $files = @(
        @{
            path = 'wrestlers/Fixture/moves.json'
            before = (Get-FileHash -LiteralPath "$journal/0.before").Hash.ToLowerInvariant()
            after = (Get-FileHash -LiteralPath "$journal/0.after").Hash.ToLowerInvariant()
        },
        @{
            path = 'wrestlers/Fixture/new.bin'
            before = $null
            after = (Get-FileHash -LiteralPath "$journal/1.after").Hash.ToLowerInvariant()
        }
    )
    @{version = 1; files = $files} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$journal/journal.json"
    $preview = & $Importer roster-polish-preview $game | ConvertFrom-Json
    if ($LASTEXITCODE -ne 0 -or $preview.status -ne 'recovery_required' -or
        (Get-Content -Raw -LiteralPath "$wrestler/moves.json") -ne 'installed') {
        throw 'Interrupted write was not detected without changing the files.'
    }

    Set-Content -NoNewline -LiteralPath "$wrestler/new.bin" 'user override after interruption'
    $result = & $Importer roster-polish-apply $game $preview.preview_id | ConvertFrom-Json
    if ($LASTEXITCODE -ne 1 -or $result.status -ne 'recovery_conflict' -or
        (Get-Content -Raw -LiteralPath "$wrestler/moves.json") -ne 'original' -or
        (Get-Content -Raw -LiteralPath "$wrestler/new.bin") -ne 'user override after interruption') {
        throw 'Recovery did not preserve the later user edit.'
    }

    Copy-Item -LiteralPath "$journal/1.after" -Destination "$wrestler/new.bin" -Force
    $result = & $Importer roster-polish-apply $game $preview.preview_id | ConvertFrom-Json
    if ($LASTEXITCODE -ne 0 -or $result.status -ne 'rolled_back' -or
        (Test-Path -LiteralPath "$wrestler/new.bin") -or
        (Get-Content -Raw -LiteralPath "$wrestler/untouched.json") -ne 'user-edit' -or
        -not (Test-Path -LiteralPath "$journal/rolled-back")) {
        throw 'Recovery was not repeatable.'
    }
} finally {
    Remove-Item -LiteralPath $game -Recurse -Force
}

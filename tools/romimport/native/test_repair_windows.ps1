# test_repair_windows.ps1 (2026-12-23, importer 2.0.1): the Hulkamania repair on the real Windows file system, with the
# packaged ri_cli.exe, on a synthetic installation (ri_cli hulkamania-repair-fixture: filler bytes, no ROM data) in a path
# with spaces, Turkish letters and CJK. Runs the same backend the window runs (preview_hulkamania_repair,
# apply_roster_polish, rollback). The importer 2.0 crash was in the window's text, which test_importer_gui.ps1 covers.
#   pwsh ./tools/romimport/native/test_repair_windows.ps1 -Package <folder with ri_cli.exe>
param([Parameter(Mandatory)] [string]$Package)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
$cli = Join-Path $Package 'ri_cli.exe'
if (-not (Test-Path -LiteralPath $cli)) { throw "ri_cli.exe not found in $Package" }
$results = [System.Collections.Generic.List[object]]::new()
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    $results.Add([pscustomobject]@{ name = $Name; pass = $Ok; detail = $Detail })
    if ($Ok) { "PASS $Name" } else { "FAIL $Name -- $Detail" }
}
function Run-Cli([string[]]$Arguments, [hashtable]$Environment = @{}) {
    $saved = @{}
    foreach ($k in $Environment.Keys) { $saved[$k] = [Environment]::GetEnvironmentVariable($k); [Environment]::SetEnvironmentVariable($k, $Environment[$k]) }
    try {
        $out = & $cli @Arguments 2> $script:errFile
        $code = $LASTEXITCODE
    } finally {
        foreach ($k in $Environment.Keys) { [Environment]::SetEnvironmentVariable($k, $saved[$k]) }
    }
    $err = if (Test-Path -LiteralPath $script:errFile) { Get-Content -Raw -Encoding utf8 -LiteralPath $script:errFile } else { '' }
    [pscustomobject]@{ code = $code; text = ($out -join "`n"); err = "$err" }
}
function Json($r) { try { $r.text | ConvertFrom-Json -Depth 64 } catch { $null } }
function Snap([string]$Game) {
    $map = @{}
    Get-ChildItem -LiteralPath $Game -Recurse -File -Force | ForEach-Object {
        $rel = [IO.Path]::GetRelativePath($Game, $_.FullName).Replace('\', '/')
        if ($rel -like 'import-reports/*' -or $rel -like '.unm*') { return }
        $map[$rel] = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    $map
}
function Same($a, $b) {
    if ($a.Count -ne $b.Count) { return $false }
    foreach ($k in $a.Keys) { if ($b[$k] -ne $a[$k]) { return $false } }
    $true
}
$root = Join-Path $env:RUNNER_TEMP ('unm repair test ' + [guid]::NewGuid().ToString('N').Substring(0, 6))
New-Item -ItemType Directory -Path $root | Out-Null
$script:errFile = Join-Path $root 'stderr.txt'
function Fresh([string]$Name) {
    $dir = Join-Path $root "$Name\Oyun Klasörü ğüşİ 試験"
    New-Item -ItemType Directory -Path (Split-Path $dir) -Force | Out-Null
    $r = Run-Cli @('hulkamania-repair-fixture', $dir)
    if ($r.code) { throw "fixture failed: $($r.err)" }
    [pscustomobject]@{ game = Join-Path $dir 'game'; fixture = Join-Path $dir 'fixture'
        expected = Get-Content -Raw -Encoding utf8 -LiteralPath (Join-Path $dir 'expected.json') | ConvertFrom-Json -AsHashtable }
}
$four = @('hulkamania64_beta2_0d14', 'hulkamania64_beta2_0d0e', 'hulkamania64_beta2_0d0f', 'hulkamania64_beta2_0d13')

# 1. the preview of every installed Hulkamania wrestler is read-only
$f = Fresh 'all'
$before = Snap $f.game
$r = Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture)
$p = Json $r
Check 'preview of 34: succeeds' ($r.code -eq 0 -and $p.status -eq 'preview') $r.err
Check 'preview of 34: no file of the installation changed' (Same $before (Snap $f.game))
Check 'preview of 34: 34 wrestlers in the report' ($p.wrestlers.Count -eq 34)
Check 'preview: every pack row has the profile the window reads (2.0 crash)' (@($p.packs | Where-Object { -not $_.profile }).Count -eq 0)
$logs = @(Get-ChildItem -LiteralPath (Join-Path $f.game 'import-reports\diagnostics') -Filter '*.log')
$logText = if ($logs.Count) { Get-Content -Raw -Encoding utf8 -LiteralPath $logs[0].FullName } else { '' }
Check 'diagnostics: one log, version, system, progress and FINAL line' ($logs.Count -eq 1 -and $logText -match 'Importer 2\.0\.1' -and
    $logText -match 'Windows' -and $logText -match '\[34/34\]' -and $logText -match 'FINAL') $logText.Substring(0, [Math]::Min(400, $logText.Length))
$saved = Join-Path $root 'preview.json'
[IO.File]::WriteAllText($saved, $r.text, [Text.UTF8Encoding]::new($false))
$t = Run-Cli @('preview-text', $saved)
Check 'window text renders for the repair preview' ($t.code -eq 0 -and $t.text -match 'onar' -and $t.text -match 'JUNK YARD DOG') $t.err
$rows = @{}; foreach ($w in $p.wrestlers) { $rows[$w.id] = $w }
foreach ($id in $f.expected.Keys) {
    $x = $f.expected[$id]; $w = $rows[$id]
    $changes = @($w.fields | Where-Object { $_.status -eq 'change' })
    if ($x.already) { Check "$($x.case): nothing to do" ($changes.Count -eq 0 -and -not $w.conflict) }
    elseif (-not $x.repaired) { Check "$($x.case): not repaired, reason reported" ($w.conflict -and @($w.fields).Count -eq 0) }
    else { Check "$($x.case): updates proposed ($id)" ($changes.Count -gt 0) }
}
Check 'override masking reported' ([bool]$rows['hulkamania64_beta2_0e03'].override_note)

# 2. apply, then compare every installed file with the preview's corrected hash
$r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture)
$a = Json $r
Check 'apply: applied and read back' ($r.code -eq 0 -and $a.status -eq 'applied' -and $a.readback_verified) "$($r.err) $($r.text.Substring(0, [Math]::Min(300, $r.text.Length)))"
$after = Snap $f.game
$bad = @(); $changed = @{}
foreach ($c in $p.file_changes) {
    $changed[$c.path] = $true
    if ($c.action -eq 'delete') { if ($after.ContainsKey($c.path)) { $bad += "not deleted $($c.path)" } }
    elseif ($after[$c.path] -ne $c.corrected_sha256) { $bad += "hash $($c.path)" }
}
Check "apply: all $($p.file_changes.Count) changed files carry the corrected hash" ($bad.Count -eq 0) ($bad | Select-Object -First 5 | Out-String)
$other = @($before.Keys | Where-Object { -not $changed[$_] -and $before[$_] -ne $after[$_] })
Check 'apply: every other file unchanged (SN, MNR, ECW, saves, select_pages, stories, settings, arena, media, overrides)' ($other.Count -eq 0) ($other | Select-Object -First 5 | Out-String)
foreach ($id in $f.expected.Keys) {
    $x = $f.expected[$id]; $folder = "wrestlers/Other/Hulkamania 64/$id"
    foreach ($file in @($x.untouched)) { if ($file) { Check "$($x.case): $file untouched" ($before["$folder/$file"] -eq $after["$folder/$file"]) } }
    if ($x.kept_name) {
        $j = Get-Content -Raw -Encoding utf8 -LiteralPath (Join-Path $f.game "$folder/wrestler.json") | ConvertFrom-Json
        Check 'user-edited name and weight kept' ($j.name -eq $x.kept_name -and $j.weight -eq 133) "$($j.name) $($j.weight)"
    }
    if ($x.kept_slot) {
        $j = Get-Content -Raw -LiteralPath (Join-Path $f.game "$folder/moves.json") | ConvertFrom-Json
        $n = Get-Content -Raw -LiteralPath (Join-Path $f.fixture "$id/new/moves.json") | ConvertFrom-Json
        Check 'user-edited taunt slot kept, the other taunts updated' ($j.slots[229][0] -eq 777 -and $j.slots[230][0] -eq $n.slots[230][0])
    }
}
foreach ($id in $four) {
    $ok = $true
    foreach ($file in @('model/c0.bin', 'photo_c1.bin', 'moves.json')) {
        $ok = $ok -and ((Get-FileHash -LiteralPath (Join-Path $f.game "wrestlers/Other/Hulkamania 64/$id/$file")).Hash -eq
                        (Get-FileHash -LiteralPath (Join-Path $f.fixture "$id/new/$file")).Hash)
    }
    Check "$($f.expected[$id].name): installed palette, portrait and taunts equal the corrected output" $ok
}
$r = Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture)
$p2 = Json $r
Check 'repeated repair: nothing left to do' ($r.code -eq 0 -and $p2.status -eq 'unchanged' -and $p2.files -eq 0) $r.err
$rb = Json (Run-Cli @('roster-polish-rollback-preview', $f.game))
$r = Run-Cli @('roster-polish-rollback-apply', $f.game, $rb.preview_id)
Check 'rollback ("Son rötuşu geri al") restores every file' ($r.code -eq 0 -and (Same $before (Snap $f.game))) $r.err

# 3. selections and refusals
$f = Fresh 'sel'
$before = Snap $f.game
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture, 'hulkamania64_beta2_0d14'))
Check 'one selected wrestler: only him' ($p.wrestlers.Count -eq 1 -and $p.wrestlers[0].id -eq 'hulkamania64_beta2_0d14')
$p = Json (Run-Cli (@('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture) + $four))
Check 'the four reported wrestlers: exactly those, only their files' ($p.wrestlers.Count -eq 4 -and
    @($p.paths | Where-Object { $path = $_; -not ($four | Where-Object { $path -like "*$_*" }) }).Count -eq 0)
$r = Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture, 'saturday_night_0001')
Check 'a non-Hulkamania wrestler is refused' ($r.code -ne 0 -and $r.err -match 'Hulkamania')
$r = Run-Cli @('hulkamania-repair-preview', $f.game)
Check 'missing source ROM: refused with a message' ($r.code -ne 0 -and $r.err -match 'ROM') $r.err
$bogus = Join-Path $root 'not a rom.z64'
[IO.File]::WriteAllBytes($bogus, [byte[]](1..255))
$r = Run-Cli @('hulkamania-repair-preview', $f.game, '--rom', $bogus)
Check 'invalid source ROM: refused with a message' ($r.code -ne 0 -and $r.err -match 'ROM') $r.err
Check 'the refusals changed nothing' (Same $before (Snap $f.game))

# 4. a locked file: the update is refused before anything is written
$f = Fresh 'lock'
$before = Snap $f.game
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
$locked = Join-Path $f.game 'wrestlers/Other/Hulkamania 64/hulkamania64_beta2_0d14/moves.json'
$stream = [IO.File]::Open($locked, 'Open', 'ReadWrite', 'None')
try { $r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture) } finally { $stream.Dispose() }
Check 'locked file: refused or rolled back, every file as before' ($r.code -ne 0 -and (Same $before (Snap $f.game))) "$($r.code) $($r.err)"
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
Check 'after the locked-file refusal: a normal preview' ($p.status -eq 'preview')

# 5. a read-only file: either the whole update applies, or it is rolled back completely
$f = Fresh 'readonly'
$before = Snap $f.game
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
$ro = Join-Path $f.game 'wrestlers/Other/Hulkamania 64/hulkamania64_beta2_0d0e/photo_c1.bin'
Set-ItemProperty -LiteralPath $ro -Name IsReadOnly -Value $true
$r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture)
$a = Json $r
$now = Snap $f.game
$all = $true
foreach ($c in $p.file_changes) { if ($c.action -ne 'delete' -and $now[$c.path] -ne $c.corrected_sha256) { $all = $false } }
Check "read-only file: all-or-nothing (status $($a.status))" (($a.status -eq 'applied' -and $all) -or ($a.status -eq 'rolled_back' -and (Same $before $now))) "$($r.err)"
Set-ItemProperty -LiteralPath $ro -Name IsReadOnly -Value $false
if ($a.status -eq 'applied') {
    $rb = Json (Run-Cli @('roster-polish-rollback-preview', $f.game))
    $null = Run-Cli @('roster-polish-rollback-apply', $f.game, $rb.preview_id)
}
Check 'read-only case: installation back to its first state' (Same $before (Snap $f.game))

# 6. a failure in the middle of the update: rolled back, reported, never a success
$f = Fresh 'failure'
$before = Snap $f.game
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
$r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture) @{ UNM_IMPORTER_TEST_FAIL_AFTER_FILES = '40' }
$a = Json $r
Check 'failure after 40 files: rolled back and reported' ($a.status -eq 'rolled_back' -and $a.error -and (Same $before (Snap $f.game))) "$($r.err) $($r.text.Substring(0, [Math]::Min(200, $r.text.Length)))"

# 7. the process ends in the middle of the update (as a crash would)
$f = Fresh 'interrupted'
$before = Snap $f.game
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
$r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture) @{ UNM_IMPORTER_TEST_EXIT_AFTER_FILES = '25' }
Check 'interrupted update: the process ended mid-way' ($r.code -eq 7) "exit $($r.code)"
Check 'interrupted update: files are half-written' (-not (Same $before (Snap $f.game)))
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
Check 'interrupted update: the next preview demands recovery, never success' ($p.status -eq 'recovery_required')
$r = Run-Cli @('hulkamania-repair-apply', $f.game, $p.preview_id, '--fixture', $f.fixture)
Check 'recovery rollback restores every file' (Same $before (Snap $f.game)) $r.err
$p = Json (Run-Cli @('hulkamania-repair-preview', $f.game, '--fixture', $f.fixture))
Check 'after recovery: a normal preview' ($p.status -eq 'preview')

$failed = @($results | Where-Object { -not $_.pass })
$summary = "Windows repair tests: $($results.Count - $failed.Count)/$($results.Count) passed"
$summary
if ($env:GITHUB_STEP_SUMMARY) { "### $summary" >> $env:GITHUB_STEP_SUMMARY; $failed | ForEach-Object { "- FAIL $($_.name)" >> $env:GITHUB_STEP_SUMMARY } }
if ($failed.Count) { throw "$($failed.Count) Windows repair test(s) failed" }

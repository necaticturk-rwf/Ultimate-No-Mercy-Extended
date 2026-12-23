# test_importer_gui.ps1 (2026-12-23, importer 2.0.1): drives the packaged "Ultimate No Mercy Importer.exe" window with UI
# Automation on the Windows runner -- the path that closed importer 2.0 on the user's PC: the repair button, the
# confirmation, the progress, the preview text, the conflict question, the apply confirmation and the result.
# Uses a synthetic installation (ri_cli hulkamania-repair-fixture, no ROM data); the window reads its test outputs through
# UNM_IMPORTER_TEST_REPAIR_FIXTURE, a test-only variable. Run A, without it, checks the missing-ROM path shows a message
# and the window stays open. ASCII only: Windows PowerShell 5.1 reads scripts in the ANSI code page.
#   powershell -File ./tools/romimport/native/test_importer_gui.ps1 -Package <folder>
param([Parameter(Mandatory = $true)] [string]$Package)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
$A = [System.Windows.Automation.AutomationElement]
$Tree = [System.Windows.Automation.TreeScope]
$exe = Join-Path $Package 'Ultimate No Mercy Importer.exe'
$cli = Join-Path $Package 'ri_cli.exe'
$results = New-Object System.Collections.Generic.List[object]
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    $results.Add([pscustomobject]@{ name = $Name; pass = $Ok; detail = $Detail })
    if ($Ok) { "PASS $Name" } else { "FAIL $Name -- $Detail" }
}
function Windows-Of($Process) {
    $c = New-Object System.Windows.Automation.PropertyCondition($A::ProcessIdProperty, $Process.Id)
    @($A::RootElement.FindAll($Tree::Children, $c))
}
function Main-Window($Process) { Windows-Of $Process | Where-Object { $_.Current.ClassName -ne '#32770' } | Select-Object -First 1 }
function Dialog($Process) { Windows-Of $Process | Where-Object { $_.Current.ClassName -eq '#32770' } | Select-Object -First 1 }
function Dialog-Text($D) {
    (@($D.FindAll($Tree::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) |
        Where-Object { $_.Current.ControlType -eq [System.Windows.Automation.ControlType]::Text } |
        ForEach-Object { $_.Current.Name }) -join ' '
}
function Press($Element) {
    $Element.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke()
}
function Press-Dialog($D, [string]$Id) {
    $b = @($D.FindAll($Tree::Descendants, (New-Object System.Windows.Automation.PropertyCondition($A::AutomationIdProperty, $Id))))
    if (-not $b.Count) { $b = @($D.FindAll($Tree::Descendants, (New-Object System.Windows.Automation.PropertyCondition($A::ControlTypeProperty, [System.Windows.Automation.ControlType]::Button)))) }
    Press $b[0]
}
function Button($W, [string]$Pattern) {
    @($W.FindAll($Tree::Descendants, (New-Object System.Windows.Automation.PropertyCondition($A::ControlTypeProperty, [System.Windows.Automation.ControlType]::Button)))) |
        Where-Object { $_.Current.Name -match $Pattern } | Select-Object -First 1
}
function Texts($W) {
    (@($W.FindAll($Tree::Descendants, (New-Object System.Windows.Automation.PropertyCondition($A::ControlTypeProperty, [System.Windows.Automation.ControlType]::Text)))) |
        ForEach-Object { $_.Current.Name }) -join "`n"
}
function Report-Text($W) {
    $best = ''
    foreach ($e in @($W.FindAll($Tree::Descendants, (New-Object System.Windows.Automation.PropertyCondition($A::ControlTypeProperty, [System.Windows.Automation.ControlType]::Edit))))) {
        try { $v = $e.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).Current.Value } catch { $v = '' }
        if ($v.Length -gt $best.Length) { $best = $v }
    }
    $best
}
function Wait-For([scriptblock]$Condition, [int]$Seconds, $Process) {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        if ($Process.HasExited) { return $null }
        $value = & $Condition
        if ($value) { return $value }
        Start-Sleep -Milliseconds 300
    }
    $null
}
function Fixture([string]$Name) {
    $dir = Join-Path $env:RUNNER_TEMP ("gui test $Name " + [guid]::NewGuid().ToString('N').Substring(0, 6))
    & $cli hulkamania-repair-fixture $dir | Out-Null
    if ($LASTEXITCODE) { throw 'fixture failed' }
    $dir
}
function Start-Importer([string]$Game) {
    $p = Start-Process -FilePath $exe -ArgumentList ('"' + $Game + '"') -PassThru
    $w = Wait-For { Main-Window $p } 60 $p
    if (-not $w) { throw "the importer window did not open (exited: $($p.HasExited))" }
    # the first scan runs on start; the repair button is enabled when it ends
    $null = Wait-For { $b = Button $w 'Hulkamania 64'; if ($b -and $b.Current.IsEnabled) { $b } } 180 $p
    @($p, $w)
}

# A. no source ROM: a Turkish message, the window stays
$dirA = Fixture 'rom'
$p, $w = Start-Importer (Join-Path $dirA 'game')
Press (Button $w 'Hulkamania 64')
$d = Wait-For { Dialog $p } 20 $p
Check 'A: the repair asks before it starts' ([bool]$d)
if ($d) { Press-Dialog $d '6' }
$d = Wait-For { $x = Dialog $p; if ($x -and (Dialog-Text $x) -match 'ROM') { $x } } 120 $p
Check 'A: missing ROM -> a message box, not a silent exit' ([bool]$d -and -not $p.HasExited) $(if ($d) { Dialog-Text $d } else { "exited: $($p.HasExited)" })
if ($d) { Press-Dialog $d '2' }
Start-Sleep 1
Check 'A: the window is still open after the error' (-not $p.HasExited)
$logsA = @(Get-ChildItem -LiteralPath (Join-Path $dirA 'game\import-reports\diagnostics') -Filter 'repair-preview-*.log' -ErrorAction SilentlyContinue)
Check 'A: a diagnostics log records the failure' ($logsA.Count -eq 1 -and (Get-Content -Raw -LiteralPath $logsA[0].FullName) -match 'FINAL failed')
if (-not $p.HasExited) { $p.CloseMainWindow() | Out-Null; $p.WaitForExit(20000) | Out-Null }

# B. the whole repair through the window on the synthetic installation
$dirB = Fixture 'repair'
$env:UNM_IMPORTER_TEST_REPAIR_FIXTURE = Join-Path $dirB 'fixture'
try { $p, $w = Start-Importer (Join-Path $dirB 'game') } finally { Remove-Item Env:UNM_IMPORTER_TEST_REPAIR_FIXTURE }
Press (Button $w 'Hulkamania 64')
$d = Wait-For { Dialog $p } 20 $p
if ($d) { Press-Dialog $d '6' }
$sawProgress = $false
$conflict = $false
$ready = Wait-For {
    $x = Dialog $p
    if ($x) {
        $t = Dialog-Text $x
        if ($t -cmatch 'ZER') { $script:conflict = $true; Press-Dialog $x '7' }   # "...UZERINE YAZILSIN MI?" -> No (keep edits)
        else { $script:dialogText = $t; return 'dialog' }
    }
    $s = Texts $w
    if ($s -match '/34') { $script:sawProgress = $true }
    if ($s -match 'nizleme haz') { 'ready' }
} 600 $p
Check 'B: the window survived the repair scan (the 2.0 crash point)' (-not $p.HasExited) "exit code $(if ($p.HasExited) { $p.ExitCode })"
Check 'B: the preview is ready' ($ready -eq 'ready') "$ready $script:dialogText"
"INFO progress text (n/34) seen by the poller: $sawProgress (the synthetic scan can be faster than the poll)"
Check 'B: the conflict question was asked (user edits found)' $conflict
$text = Report-Text $w
Check 'B: the preview text lists the repair, the profile and the reported wrestlers' ($text -match 'onar' -and $text -match 'Original ROM Accurate' -and
    $text -match 'JUNK YARD DOG' -and $text -match 'ROCKY JOHNSON' -and $text -match 'ADRIAN ADONIS' -and $text -match 'TONY ATLAS') $text.Substring(0, [Math]::Min(300, $text.Length))
$before = (Get-FileHash -LiteralPath (Join-Path $dirB 'game\wrestlers\Other\Hulkamania 64\hulkamania64_beta2_0d14\moves.json')).Hash
Press (Button $w 'nizlemeyi uygula')
$d = Wait-For { Dialog $p } 20 $p
if ($d) { Press-Dialog $d '6' }
$done = Wait-For { $x = Dialog $p; if ($x -and (Dialog-Text $x) -match 'uyguland') { $x } } 300 $p
Check 'B: the apply ends with a success message' ([bool]$done) $(if ($p.HasExited) { "exited $($p.ExitCode)" })
if ($done) { Press-Dialog $done '2' }
$game = Join-Path $dirB 'game\wrestlers\Other\Hulkamania 64'
$fixture = Join-Path $dirB 'fixture'
$same = $true
foreach ($id in @('hulkamania64_beta2_0d14', 'hulkamania64_beta2_0d0e', 'hulkamania64_beta2_0d0f', 'hulkamania64_beta2_0d13')) {
    foreach ($f in @('model\c0.bin', 'photo_c1.bin', 'moves.json')) {
        if ((Get-FileHash -LiteralPath (Join-Path $game "$id\$f")).Hash -ne (Get-FileHash -LiteralPath (Join-Path $fixture "$id\new\$f")).Hash) { $same = $false }
    }
}
Check 'B: the four reported wrestlers now carry the corrected files' ($same -and $before -ne (Get-FileHash -LiteralPath (Join-Path $game 'hulkamania64_beta2_0d14\moves.json')).Hash)
$kept = Get-Content -Raw -LiteralPath (Join-Path $game 'hulkamania64_beta2_0e00\moves.json') | ConvertFrom-Json
Check 'B: the user-edited taunt was kept ("No" to overwrite)' ($kept.slots[229][0] -eq 777)
$logs = @(Get-ChildItem -LiteralPath (Join-Path $dirB 'game\import-reports\diagnostics') -Filter '*.log')
$previewLog = $logs | Where-Object { $_.Name -like 'repair-preview-*' } | Select-Object -Last 1
Check 'B: the preview log has a progress line per wrestler' ($previewLog -and ([regex]::Matches((Get-Content -Raw -LiteralPath $previewLog.FullName), '\[\d+/34\]')).Count -ge 34)
$applyLog = $logs | Where-Object { $_.Name -like 'repair-apply-*' } | Select-Object -First 1
Check 'B: diagnostics logs for the preview and the apply' ($logs.Count -ge 2 -and $applyLog -and (Get-Content -Raw -LiteralPath $applyLog.FullName) -match 'FINAL apply applied')
$p.CloseMainWindow() | Out-Null
$exited = $p.WaitForExit(20000)
Check 'B: the window closes normally' ($exited -and $p.ExitCode -eq 0) "exit $(if ($exited) { $p.ExitCode })"

$failed = @($results | Where-Object { -not $_.pass })
$summary = "Importer window tests: $($results.Count - $failed.Count)/$($results.Count) passed"
$summary
if ($env:GITHUB_STEP_SUMMARY) { "### $summary" | Out-File -Append -Encoding utf8 $env:GITHUB_STEP_SUMMARY; $failed | ForEach-Object { "- FAIL $($_.name)" | Out-File -Append -Encoding utf8 $env:GITHUB_STEP_SUMMARY } }
if ($failed.Count) { throw "$($failed.Count) importer window test(s) failed" }

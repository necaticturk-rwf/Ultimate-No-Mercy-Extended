# test_importer_gui.ps1 (2026-12-23, importer 2.0.1): drives the packaged "Ultimate No Mercy Importer.exe" window on the
# Windows runner through plain Win32 messages (window classes, control IDs, WM_COMMAND, WM_GETTEXT) -- the path that
# closed importer 2.0 on the user's PC: the repair button, the confirmation, the scan, the preview text, the conflict
# question, the apply confirmation and the result. (UI Automation did not see the controls on the runner.)
# Uses a synthetic installation (ri_cli hulkamania-repair-fixture, no ROM data); the window reads its test outputs through
# UNM_IMPORTER_TEST_REPAIR_FIXTURE, a test-only variable. Run A, without it, checks the missing-ROM path shows a message
# and the window stays open. ASCII only: Windows PowerShell 5.1 reads scripts in the ANSI code page.
#   powershell -File ./tools/romimport/native/test_importer_gui.ps1 -Package <folder>
param([Parameter(Mandatory = $true)] [string]$Package)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public static class UnmWin {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, EnumProc f, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "SendMessageTimeoutW")]
    static extern IntPtr SendText(IntPtr h, uint m, IntPtr w, StringBuilder l, uint flags, uint ms, out IntPtr result);
    [DllImport("user32.dll", EntryPoint = "SendMessageTimeoutW")]
    static extern IntPtr SendPlain(IntPtr h, uint m, IntPtr w, IntPtr l, uint flags, uint ms, out IntPtr result);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern int GetDlgCtrlID(IntPtr h);
    public static string Cls(IntPtr h) { var s = new StringBuilder(256); GetClassNameW(h, s, 256); return s.ToString(); }
    public static string Text(IntPtr h) {
        IntPtr n; SendPlain(h, 0x000E, IntPtr.Zero, IntPtr.Zero, 2, 5000, out n);
        var s = new StringBuilder(n.ToInt32() + 2); IntPtr r;
        SendText(h, 0x000D, (IntPtr)(n.ToInt32() + 1), s, 2, 5000, out r);
        return s.ToString();
    }
    public static List<IntPtr> Tops(uint pid) {
        var r = new List<IntPtr>();
        EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) r.Add(h); return true; }, IntPtr.Zero);
        return r;
    }
    public static List<IntPtr> Kids(IntPtr w) { var r = new List<IntPtr>(); EnumChildWindows(w, (h, l) => { r.Add(h); return true; }, IntPtr.Zero); return r; }
    public static void Click(IntPtr parent, int id) { PostMessageW(parent, 0x0111, (IntPtr)id, GetDlgItem(parent, id)); }
}
"@
$HULK_REPAIR = 124; $POLISH = 107
$exe = Join-Path $Package 'Ultimate No Mercy Importer.exe'
$cli = Join-Path $Package 'ri_cli.exe'
$results = New-Object System.Collections.Generic.List[object]
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    $results.Add([pscustomobject]@{ name = $Name; pass = $Ok; detail = $Detail })
    if ($Ok) { Write-Host "PASS $Name" } else { Write-Host "FAIL $Name -- $Detail" }
}
function Main-Window($Process) { [UnmWin]::Tops([uint32]$Process.Id) | Where-Object { [UnmWin]::Cls($_) -eq 'UltimateNoMercyImporter' } | Select-Object -First 1 }
function Dialog($Process) { [UnmWin]::Tops([uint32]$Process.Id) | Where-Object { [UnmWin]::Cls($_) -eq '#32770' } | Select-Object -First 1 }
function Dialog-Text($D) { (@([UnmWin]::Kids($D)) | Where-Object { [UnmWin]::Cls($_) -eq 'Static' } | ForEach-Object { [UnmWin]::Text($_) }) -join ' ' }
function Press-Dialog($D, [int]$Id) {
    if ([UnmWin]::GetDlgItem($D, $Id) -eq [IntPtr]::Zero) { foreach ($other in 1, 2, 6, 7) { if ([UnmWin]::GetDlgItem($D, $other) -ne [IntPtr]::Zero) { $Id = $other; break } } }
    [UnmWin]::Click($D, $Id)
}
function Statics($W) { (@([UnmWin]::Kids($W)) | Where-Object { [UnmWin]::Cls($_) -eq 'Static' } | ForEach-Object { [UnmWin]::Text($_) }) -join "`n" }
function Report-Text($W) {
    $best = ''
    foreach ($e in @([UnmWin]::Kids($W) | Where-Object { [UnmWin]::Cls($_) -eq 'Edit' })) { $v = [UnmWin]::Text($e); if ($v.Length -gt $best.Length) { $best = $v } }
    $best
}
function Dump($W, $Process) {
    Write-Host "--- window dump (exited: $($Process.HasExited)) ---"
    foreach ($t in @([UnmWin]::Tops([uint32]$Process.Id))) { Write-Host ("top {0} '{1}'" -f [UnmWin]::Cls($t), [UnmWin]::Text($t)) }
    if ($W) { foreach ($k in @([UnmWin]::Kids($W))) { $x = [UnmWin]::Text($k); if ($x.Length -gt 120) { $x = $x.Substring(0, 120) }
        Write-Host ("  {0} id={1} enabled={2} '{3}'" -f [UnmWin]::Cls($k), [UnmWin]::GetDlgCtrlID($k), [UnmWin]::IsWindowEnabled($k), $x) } }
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
    if (-not $w) { Dump $null $p; throw "the importer window did not open (exited: $($p.HasExited))" }
    # the first scan runs on start; the repair button is enabled when it ends
    $ok = Wait-For { [UnmWin]::IsWindowEnabled([UnmWin]::GetDlgItem($w, $HULK_REPAIR)) } 180 $p
    if (-not $ok) { Dump $w $p; throw 'the repair button did not become enabled after the first scan' }
    $p; $w
}

# A. no source ROM: a Turkish message, the window stays
$dirA = Fixture 'rom'
$pA = Start-Importer (Join-Path $dirA 'game')
$p = $pA[0]; $w = $pA[1]
[UnmWin]::Click($w, $HULK_REPAIR)
$d = Wait-For { Dialog $p } 20 $p
Check 'A: the repair asks before it starts' ([bool]$d)
if ($d) { Press-Dialog $d 6 }
$d = Wait-For { $x = Dialog $p; if ($x -and (Dialog-Text $x) -match 'ROM') { $x } } 120 $p
Check 'A: missing ROM -> a message box, not a silent exit' ([bool]$d -and -not $p.HasExited) $(if ($d) { Dialog-Text $d } else { "exited: $($p.HasExited)" })
if (-not $d) { Dump $w $p }
if ($d) { Write-Host "    message: $(Dialog-Text $d)"; Press-Dialog $d 1 }
Start-Sleep 1
Check 'A: the window is still open after the error' (-not $p.HasExited)
$logsA = @(Get-ChildItem -LiteralPath (Join-Path $dirA 'game\import-reports\diagnostics') -Filter 'repair-preview-*.log' -ErrorAction SilentlyContinue)
Check 'A: a diagnostics log records the failure' ($logsA.Count -eq 1 -and (Get-Content -Raw -LiteralPath $logsA[0].FullName) -match 'FINAL failed')
if (-not $p.HasExited) { $p.CloseMainWindow() | Out-Null; $p.WaitForExit(20000) | Out-Null }

# B. the whole repair through the window on the synthetic installation
$dirB = Fixture 'repair'
$env:UNM_IMPORTER_TEST_REPAIR_FIXTURE = Join-Path $dirB 'fixture'
try { $pB = Start-Importer (Join-Path $dirB 'game') } finally { Remove-Item Env:UNM_IMPORTER_TEST_REPAIR_FIXTURE }
$p = $pB[0]; $w = $pB[1]
[UnmWin]::Click($w, $HULK_REPAIR)
$d = Wait-For { Dialog $p } 20 $p
if ($d) { Press-Dialog $d 6 }
$script:sawProgress = $false
$script:conflict = $false
$script:dialogText = ''
$ready = Wait-For {
    $x = Dialog $p
    if ($x) {
        $t = Dialog-Text $x
        if ($t -cmatch 'ZER') { $script:conflict = $true; Press-Dialog $x 7; Start-Sleep -Milliseconds 500 }   # "...UZERINE YAZILSIN MI?" -> No
        else { $script:dialogText = $t; return 'dialog' }
    }
    $s = Statics $w
    if ($s -match '/34') { $script:sawProgress = $true }
    if ($s -match 'nizleme haz') { 'ready' }
} 600 $p
Check 'B: the window survived the repair scan (the 2.0 crash point)' (-not $p.HasExited) "exit code $(if ($p.HasExited) { '0x{0:X8}' -f $p.ExitCode })"
Check 'B: the preview is ready' ($ready -eq 'ready') "$ready $script:dialogText"
if ($ready -ne 'ready') { Dump $w $p }
Write-Host "INFO progress text (n/34) seen by the poller: $script:sawProgress (the synthetic scan can be faster than the poll)"
Check 'B: the conflict question was asked (user edits found)' $script:conflict
$text = if (-not $p.HasExited) { Report-Text $w } else { '' }
Check 'B: the preview text lists the repair, the profile and the reported wrestlers' ($text -match 'onar' -and $text -match 'Original ROM Accurate' -and
    $text -match 'JUNK YARD DOG' -and $text -match 'ROCKY JOHNSON' -and $text -match 'ADRIAN ADONIS' -and $text -match 'TONY ATLAS') $text.Substring(0, [Math]::Min(300, $text.Length))
$before = (Get-FileHash -LiteralPath (Join-Path $dirB 'game\wrestlers\Other\Hulkamania 64\hulkamania64_beta2_0d14\moves.json')).Hash
if (-not $p.HasExited) { [UnmWin]::Click($w, $POLISH) }
$d = Wait-For { Dialog $p } 20 $p
if ($d) { Press-Dialog $d 6 }
$done = Wait-For { $x = Dialog $p; if ($x -and (Dialog-Text $x) -match 'uyguland') { $x } } 300 $p
Check 'B: the apply ends with a success message' ([bool]$done) $(if ($p.HasExited) { 'exited 0x{0:X8}' -f $p.ExitCode } else { Statics $w })
if ($done) { Press-Dialog $done 1 }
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
if (-not $p.HasExited) { $p.CloseMainWindow() | Out-Null }
$exited = $p.WaitForExit(20000)
Check 'B: the window closes normally' ($exited -and $p.ExitCode -eq 0) "exit $(if ($exited) { $p.ExitCode })"

$failed = @($results | Where-Object { -not $_.pass })
$summary = "Importer window tests: $($results.Count - $failed.Count)/$($results.Count) passed"
Write-Host $summary
if ($env:GITHUB_STEP_SUMMARY) { "### $summary" | Out-File -Append -Encoding utf8 $env:GITHUB_STEP_SUMMARY; $failed | ForEach-Object { "- FAIL $($_.name)" | Out-File -Append -Encoding utf8 $env:GITHUB_STEP_SUMMARY } }
if ($failed.Count) { throw "$($failed.Count) importer window test(s) failed" }

# Windows PowerShell 5.1 or PowerShell 7. Run from the extracted Actions kit.
[CmdletBinding(DefaultParameterSetName='Build')]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [string]$Rom,
    [Parameter(Mandatory, ParameterSetName='Build')]
    [Parameter(Mandatory, ParameterSetName='Generate')][string]$WorkDir,
    [Parameter(Mandatory, ParameterSetName='Check')][switch]$CheckOnly,
    [Parameter(Mandatory, ParameterSetName='Generate')][switch]$GenerateOnly,
    [ValidateRange(1,16)][int]$Jobs = 2
)
$ErrorActionPreference = 'Stop'
$python = Join-Path $PSScriptRoot 'python\python.exe'
if (-not (Test-Path -LiteralPath $python -PathType Leaf)) {
    throw 'GitHub Actions Local-Build-Kit ZIP dosyasinin tamamini kisa bir yola cikarin. Kurulum kilavuzuna bakin.'
}
$buildArgs = @('-I', '-B', '-X', 'utf8', (Join-Path $PSScriptRoot 'build_local.py'),
               '--game', $GameDir, '--jobs', $Jobs)
if ($Rom) { $buildArgs += @('--rom', $Rom) }
if ($CheckOnly) {
    $buildArgs += '--check-only'
} else {
    $buildArgs += @('--work', $WorkDir)
    if ($GenerateOnly) { $buildArgs += '--generate-only' }
}
& $python @buildArgs
if ($LASTEXITCODE -ne 0) { throw "NMU islemi tamamlanamadi (kod $LASTEXITCODE). Yukaridaki adimi kontrol edin." }

# Run from the extracted Phase 1.1 update artifact. No network or global installation.
[CmdletBinding(DefaultParameterSetName='Update')]
param(
    [string]$WorkDir = 'C:\NMU1',
    [Parameter(Mandatory,ParameterSetName='Check')][switch]$CheckOnly,
    [Parameter(Mandatory,ParameterSetName='Rollback')][switch]$Rollback,
    [Parameter(ParameterSetName='Check')]
    [Parameter(ParameterSetName='Update')][switch]$UsePackageAssets,
    [Parameter(ParameterSetName='Update')][ValidateRange(1,16)][int]$Jobs = 2
)
$ErrorActionPreference = 'Stop'
$python = Join-Path $PSScriptRoot 'python\python.exe'
$archive = Join-Path $PSScriptRoot 'update.pyz'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '@ARCHIVE_SHA256@' -or
    (Get-FileHash -LiteralPath $python -Algorithm SHA256).Hash -ne '@PYTHON_SHA256@') {
    throw 'Guncelleme paketi dogrulanamadi. Resmi Actions ZIP dosyasini yeni klasore cikarin.'
}
$root = (Get-Item -LiteralPath $WorkDir).FullName
if (-not $CheckOnly) {
    $game = Join-Path $root 'game\Ultimate No Mercy.exe'
    if (Get-Process -Name 'Ultimate No Mercy' -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $game }) {
        throw 'Once NMU test oyununu kapatin.'
    }
}
$params = @('-I', '-B', '-X', 'utf8', $archive, '--work', $root, '--jobs', $Jobs)
if ($CheckOnly) { $params += '--check-only' }
if ($Rollback) { $params += '--rollback' }
if ($UsePackageAssets) { $params += '--use-package-assets' }
& $python @params
if ($LASTEXITCODE) { throw "NMU islemi durdu. Yukaridaki uyariyi kontrol edin." }

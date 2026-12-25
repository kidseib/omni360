# Build OmniConnectXHost.xex with Visual Studio 2010 + Xbox 360 XDK 2.0.21256.3.
# No deploy, no console connection. Run from anywhere:
#   powershell.exe -NoProfile -ExecutionPolicy Bypass -File build.ps1
param(
    [string]$XdkDir = "",
    [string]$VCTargetsPath = "",
    [string]$Configuration = "Release"
)
$ErrorActionPreference = 'Stop'
$proj = Join-Path $PSScriptRoot 'OmniConnectXHost.vcxproj'

$pf86 = [Environment]::GetFolderPath('ProgramFilesX86')
if (-not $XdkDir) {
    $cands = @($env:XEDK, (Join-Path $pf86 'Microsoft Xbox 360 SDK'))
    foreach ($c in $cands) { if ($c -and (Test-Path -LiteralPath (Join-Path $c 'bin\win32\imagexex.exe'))) { $XdkDir = $c; break } }
}
if (-not $XdkDir) { Write-Host "ERROR: Xbox 360 XDK not found; pass -XdkDir."; exit 1 }
$XdkDir = (Resolve-Path -LiteralPath $XdkDir).Path

if (-not $VCTargetsPath) {
    $cands = @($env:VCTargetsPath, (Join-Path $pf86 'MSBuild\Microsoft.Cpp\v4.0'))
    foreach ($c in $cands) { if ($c -and (Test-Path -LiteralPath (Join-Path $c 'Microsoft.Cpp.Default.props'))) { $VCTargetsPath = $c; break } }
}
if (-not $VCTargetsPath) { Write-Host "ERROR: VS2010 C++ targets not found; pass -VCTargetsPath."; exit 1 }
$VCTargetsPath = (Resolve-Path -LiteralPath $VCTargetsPath).Path

$msbuild = Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\MSBuild.exe'
if (-not (Test-Path -LiteralPath $msbuild)) { Write-Host "ERROR: MSBuild 4.0 not found at $msbuild"; exit 1 }

$env:XEDK = $XdkDir
$env:VCTargetsPath = $VCTargetsPath
foreach ($d in @('bin\win32', 'bin', 'bin\x64')) {
    $p = Join-Path $XdkDir $d
    if (Test-Path -LiteralPath $p) { $env:PATH = $p + ';' + $env:PATH }
}
$log = Join-Path $PSScriptRoot 'Build\build.log'
New-Item -ItemType Directory -Force -Path (Join-Path $PSScriptRoot 'Build') | Out-Null
Write-Host "XDK: $XdkDir"
Write-Host "VCTargetsPath: $VCTargetsPath"
Write-Host "MSBuild: $msbuild"
& $msbuild $proj /t:Rebuild /p:Configuration=$Configuration '/p:Platform=Xbox 360' "/p:VCTargetsPath=$VCTargetsPath" "/p:XDKInstallDir=$XdkDir" '/p:PostBuildEventUseInBuild=false' '/p:RunPostBuildEvent=Never' '/v:minimal' '/nologo' "/flp:LogFile=$log;Verbosity=normal"
$code = $LASTEXITCODE
Write-Host "MSBuild exit code: $code"
if ($code -ne 0) { exit $code }
$xex = Join-Path $PSScriptRoot 'Build\OmniConnectXHost.xex'
if (-not (Test-Path -LiteralPath $xex)) { Write-Host "ERROR: build passed but $xex is missing"; exit 1 }
$fi = Get-Item -LiteralPath $xex
$sha = (Get-FileHash -LiteralPath $xex -Algorithm SHA256).Hash.ToLower()
Write-Host ("XEX: {0}  {1} bytes" -f $fi.FullName, $fi.Length)
Write-Host ("SHA256: {0}" -f $sha)

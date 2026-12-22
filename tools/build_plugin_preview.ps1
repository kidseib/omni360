# Windows PowerShell 5.1+; authorized VS2010 + Xbox 360 XDK required.
# Detects VS2010 C++ targets and the Xbox 360 XDK, builds Release | Xbox 360
# with no deploy, checks the XEX2 header and stages a candidate.
# No install, FTP deploy, launch, or console connection.
[CmdletBinding()]
param(
    [string]$RepoPath = "",
    [string]$MSBuildPath = "",
    [string]$OutputDirectory = "",
    [string]$VSInstallDir = "",
    [string]$VCTargetsPath = "",
    [string]$XdkDir = ""
)
$ErrorActionPreference = 'Stop'

function Stop-WithError([string]$message) {
    Write-Host ("ERROR: " + $message)
    exit 1
}

function Get-RegString([string]$Path, [string]$Name) {
    if (-not (Test-Path -LiteralPath $Path)) { return $null }
    try {
        $item = Get-ItemProperty -LiteralPath $Path -ErrorAction Stop
        if ($Name -eq '(default)') { $value = $item.'(default)' } else { $value = $item.$Name }
        if ($value -is [string] -and $value.Trim().Length -gt 0) { return $value.Trim().TrimEnd('\') }
    } catch { }
    return $null
}

function Add-Candidate($List, [string]$Path) {
    if ($Path -and $Path.Trim().Length -gt 0) { [void]$List.Add($Path.Trim()) }
}

function Read-BigEndian32([byte[]]$Bytes, [int]$Offset) {
    return [uint32](([uint64]$Bytes[$Offset] -shl 24) -bor
                    ([uint64]$Bytes[$Offset + 1] -shl 16) -bor
                    ([uint64]$Bytes[$Offset + 2] -shl 8) -bor
                    [uint64]$Bytes[$Offset + 3])
}

# Title ID at offset 12 of the XEX2 execution-info optional header (key 0x00040006).
function Get-XexTitleId([string]$Path) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 0x20) { return $null }
    $count = Read-BigEndian32 $bytes 0x14
    if ($count -lt 1 -or $count -gt 128) { return $null }
    for ($i = 0; $i -lt $count; $i++) {
        $h = 0x18 + $i * 8
        if ($h + 8 -gt $bytes.Length) { break }
        if ((Read-BigEndian32 $bytes $h) -eq 0x00040006) {
            $info = Read-BigEndian32 $bytes ($h + 4)
            if ($info + 16 -le $bytes.Length) {
                return ("0x{0:X8}" -f (Read-BigEndian32 $bytes ($info + 12)))
            }
        }
    }
    return $null
}

# $PSScriptRoot is empty in a param() default under Windows PowerShell 5.1.
if (-not $RepoPath) { $RepoPath = Split-Path -Parent $PSScriptRoot }
if (-not (Test-Path -LiteralPath $RepoPath -PathType Container)) {
    Stop-WithError "RepoPath does not exist: $RepoPath"
}
$repo = (Resolve-Path -LiteralPath $RepoPath).Path
if (-not (Test-Path -LiteralPath (Join-Path $repo 'Omni360.sln') -PathType Leaf)) {
    Stop-WithError "RepoPath does not contain Omni360.sln: $repo"
}

$pf86 = [Environment]::GetFolderPath('ProgramFilesX86')
$pf = [Environment]::GetFolderPath('ProgramFiles')

# --- MSBuild 4.0 -----------------------------------------------------------
$msbuildCandidates = New-Object System.Collections.Generic.List[string]
Add-Candidate $msbuildCandidates $MSBuildPath
if ($env:WINDIR) {
    Add-Candidate $msbuildCandidates (Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\MSBuild.exe')
    Add-Candidate $msbuildCandidates (Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\MSBuild.exe')
}
$msbuild = $null
foreach ($c in $msbuildCandidates) {
    if (Test-Path -LiteralPath $c -PathType Leaf) { $msbuild = (Resolve-Path -LiteralPath $c).Path; break }
}
Write-Host ("MSBuild: " + $(if ($msbuild) { $msbuild } else { '(not found)' }))
Write-Host "Platform: Xbox 360 | Configuration: Release"
if (-not $msbuild) {
    Stop-WithError "Missing MSBuild 4.0; install Microsoft Visual Studio 2010 or pass -MSBuildPath."
}

# --- Visual Studio 2010 with Visual C++ ------------------------------------
# Install directory from the registry (HKLM/HKCU, 32- and 64-bit views),
# %VSINSTALLDIR%, the standard Program Files folders or -VSInstallDir.
$vsCandidates = New-Object System.Collections.Generic.List[string]
Add-Candidate $vsCandidates $VSInstallDir
foreach ($key in @('HKLM:\SOFTWARE\WOW6432Node\Microsoft\VisualStudio\10.0',
                   'HKLM:\SOFTWARE\Microsoft\VisualStudio\10.0',
                   'HKCU:\SOFTWARE\Microsoft\VisualStudio\10.0')) {
    $ide = Get-RegString $key 'InstallDir'
    if ($ide) {
        $common7 = Split-Path -Parent $ide
        if ($common7) { Add-Candidate $vsCandidates (Split-Path -Parent $common7) }
    }
}
Add-Candidate $vsCandidates $env:VSINSTALLDIR
foreach ($root in @($pf86, $pf)) {
    if ($root) { Add-Candidate $vsCandidates (Join-Path $root 'Microsoft Visual Studio 10.0') }
}
$vsRootFound = $null
foreach ($c in $vsCandidates) {
    if (Test-Path -LiteralPath $c -PathType Container) { $vsRootFound = (Resolve-Path -LiteralPath $c).Path; break }
}

# VC targets: Microsoft.Cpp.Default.props lives under MSBuild\Microsoft.Cpp\v4.0.
$vcCandidates = New-Object System.Collections.Generic.List[string]
Add-Candidate $vcCandidates $VCTargetsPath
Add-Candidate $vcCandidates $env:VCTargetsPath
foreach ($root in @($pf86, $pf)) {
    if ($root) { Add-Candidate $vcCandidates (Join-Path $root 'MSBuild\Microsoft.Cpp\v4.0') }
}
if ($vsRootFound) {
    $vsParent = Split-Path -Parent $vsRootFound
    if ($vsParent) { Add-Candidate $vcCandidates (Join-Path $vsParent 'MSBuild\Microsoft.Cpp\v4.0') }
}
$vcRoot = $null
foreach ($c in $vcCandidates) {
    if (Test-Path -LiteralPath (Join-Path $c 'Microsoft.Cpp.Default.props') -PathType Leaf) {
        $vcRoot = (Resolve-Path -LiteralPath $c).Path
        break
    }
}
$defaultVc = if ($pf86) { Join-Path $pf86 'MSBuild\Microsoft.Cpp\v4.0' } else { 'C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0' }
if (-not $vcRoot) {
    Stop-WithError "Missing Microsoft Visual Studio 2010 with Visual C++ (Microsoft.Cpp.Default.props not found in $defaultVc); install VS2010 with Visual C++ or pass -VCTargetsPath."
}

# --- Xbox 360 XDK ----------------------------------------------------------
# %XEDK%, registry, the standard install folder or -XdkDir; its VS2010
# integration adds the "Xbox 360" platform under VCTargetsPath\Platforms.
$xdkCandidates = New-Object System.Collections.Generic.List[string]
Add-Candidate $xdkCandidates $XdkDir
Add-Candidate $xdkCandidates $env:XEDK
foreach ($key in @('HKLM:\SOFTWARE\WOW6432Node\Microsoft\Xbox 360 SDK',
                   'HKLM:\SOFTWARE\Microsoft\Xbox 360 SDK',
                   'HKCU:\SOFTWARE\Microsoft\Xbox 360 SDK')) {
    foreach ($name in @('InstallDir', 'Install Path', 'InstallPath', 'Path', '(default)')) {
        Add-Candidate $xdkCandidates (Get-RegString $key $name)
    }
}
foreach ($root in @($pf86, $pf)) {
    if ($root) { Add-Candidate $xdkCandidates (Join-Path $root 'Microsoft Xbox 360 SDK') }
}
$xdkRoot = $null
foreach ($c in $xdkCandidates) {
    if (Test-Path -LiteralPath $c -PathType Container) { $xdkRoot = (Resolve-Path -LiteralPath $c).Path; break }
}
$xdkExpected = if ($pf86) { Join-Path $pf86 'Microsoft Xbox 360 SDK' } else { 'C:\Program Files (x86)\Microsoft Xbox 360 SDK' }
if (-not $xdkRoot) {
    Stop-WithError "Missing Microsoft Xbox 360 SDK (XDK): not found in %XEDK%, the registry or $xdkExpected; install the authorized XDK with its VS2010 integration or pass -XdkDir."
}
$platformDir = Join-Path $vcRoot 'Platforms\Xbox 360'
if (-not (Test-Path -LiteralPath $platformDir -PathType Container)) {
    Stop-WithError "Missing Xbox 360 MSBuild integration for VS2010 ($platformDir not found); reinstall the authorized Xbox 360 XDK's Visual Studio 2010 integration."
}

Write-Host ("Visual Studio 2010: " + $(if ($vsRootFound) { $vsRootFound } else { '(not in registry or Program Files; using VC targets below)' }))
Write-Host "VCTargetsPath: $vcRoot"
Write-Host "Xbox 360 XDK: $xdkRoot"
Write-Host "Xbox 360 platform: $platformDir"

Push-Location $repo
try {
    $sha = (git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $sha -notmatch '^[a-f0-9]{40}$') { Stop-WithError "Cannot identify source commit." }
    $dirty = @(git status --porcelain --untracked-files=no)
    if ($LASTEXITCODE -ne 0 -or $dirty.Count -gt 0) {
        Stop-WithError "Commit tracked source changes first in your isolated branch."
    }
    if (-not $OutputDirectory) {
        $OutputDirectory = Join-Path (Split-Path -Parent $repo) ("Omni360-candidate-" + $sha.Substring(0, 12))
    }
    if (Test-Path -LiteralPath $OutputDirectory) {
        Stop-WithError "Output directory already exists; choose a new directory: $OutputDirectory"
    }
    $out = (New-Item -ItemType Directory -Path $OutputDirectory).FullName
    $xex = Join-Path $repo 'Release\Omni360.xex'
    $started = [DateTime]::UtcNow
    $log = Join-Path $out 'build.log'
    $env:XEDK = $xdkRoot
    $env:VCTargetsPath = $vcRoot
    # XDK tools (bundler, imagexex and others) live in bin\win32; add them
    # like the XDK environment script does so custom build steps find them.
    foreach ($xdkBin in @((Join-Path $xdkRoot 'bin\win32'), (Join-Path $xdkRoot 'bin'), (Join-Path $xdkRoot 'bin\x64'))) {
        if (Test-Path -LiteralPath $xdkBin -PathType Container) {
            $env:PATH = $xdkBin + ';' + $env:PATH
        }
    }
    Write-Host "Building $sha via MSBuild (no deploy)..."
    $msbuildArgs = @(
        (Join-Path $repo 'Omni360.sln'),
        '/t:Rebuild',
        '/p:Configuration=Release',
        '/p:Platform=Xbox 360',
        "/p:VCTargetsPath=$vcRoot",
        "/p:XDKInstallDir=$xdkRoot",
        '/p:UseEnv=true',
        '/p:PostBuildEventUseInBuild=false',
        '/p:RunPostBuildEvent=Never',
        '/v:minimal',
        '/nologo',
        "/flp:LogFile=$log;Verbosity=normal"
    )
    & $msbuild @msbuildArgs
    $exit = $LASTEXITCODE
    if ($exit -ne 0) { Stop-WithError "MSBuild failed (exit $exit). See $log. No candidate staged." }
    if (-not (Test-Path -LiteralPath $xex -PathType Leaf)) {
        Stop-WithError "Build exited but expected $xex is missing. No candidate staged."
    }
    if ((Get-Item -LiteralPath $xex).LastWriteTimeUtc -lt $started) {
        Stop-WithError "XEX is stale. No candidate staged."
    }
    $stream = [IO.File]::OpenRead($xex)
    try {
        $magic = New-Object byte[] 4
        if ($stream.Read($magic, 0, 4) -ne 4 -or [Text.Encoding]::ASCII.GetString($magic) -ne 'XEX2') {
            Stop-WithError "Output does not have XEX2 magic. No candidate staged."
        }
    } finally { $stream.Dispose() }

    $titleId = Get-XexTitleId $xex
    $expectedTitleId = $null
    $projectText = Get-Content -Raw -LiteralPath (Join-Path $repo 'XboxTLS2.vcxproj')
    if ($projectText -match '<TitleID>\s*(0x[0-9A-Fa-f]+)') {
        $expectedTitleId = "0x{0:X8}" -f [Convert]::ToUInt32($Matches[1].Substring(2), 16)
    }
    if (-not $titleId) {
        Stop-WithError "Could not read the XEX2 execution-info title ID. No candidate staged."
    }
    if ($expectedTitleId -and ($titleId.ToLower() -ne $expectedTitleId.ToLower())) {
        Stop-WithError "XEX title ID $titleId does not match XboxTLS2.vcxproj ($expectedTitleId). No candidate staged."
    }

    $candidate = Join-Path $out 'Omni360.xex'
    Copy-Item -LiteralPath $xex -Destination $candidate
    $hash = Get-FileHash -Path $candidate -Algorithm SHA256
    $info = @(
        "Commit: $sha",
        "SHA256: $($hash.Hash)",
        "Bytes: $((Get-Item -LiteralPath $candidate).Length)",
        "XEX modified UTC: $((Get-Item -LiteralPath $candidate).LastWriteTimeUtc.ToString('o'))",
        "Title ID: $titleId (expected: $expectedTitleId)",
        "Build UTC: $([DateTime]::UtcNow.ToString('o'))",
        "Xbox hardware: NOT TESTED",
        "XEX magic check only; not a hardware validation."
    )
    $info | Set-Content -Encoding UTF8 (Join-Path $out 'BUILD-INFO.txt')
    Write-Host "XEX2 magic OK. Title ID: $titleId. Bytes: $((Get-Item -LiteralPath $candidate).Length). SHA256: $($hash.Hash)"
    $pc = New-Item -ItemType Directory -Path (Join-Path $out 'PC-Bridge')
    foreach ($name in @('OmniNetISO.py', 'START-OMNI-NETISO.cmd', 'TEST-OMNI-NETISO.cmd', 'README.md', 'test_bridge.py')) {
        Copy-Item -LiteralPath (Join-Path $repo "plugins\netiso\pc\$name") -Destination $pc.FullName
    }
    foreach ($doc in @('TEST-ON-XBOX.md', 'XDK-READY.md')) {
        Copy-Item -LiteralPath (Join-Path $repo "docs\dev\$doc") -Destination $out
    }
    Write-Host "Candidate staged at $out. Runtime assets are embedded in Omni360.xex per COMPILING.md. Hardware NOT TESTED. No deployment performed."
} finally { Pop-Location }

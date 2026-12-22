# Windows PowerShell 5.1+; authorized VS2010 + Xbox 360 XDK required.
# No install, FTP deploy, launch, or console connection.
[CmdletBinding()]
param(
    [string]$RepoPath = "",
    [string]$MSBuildPath = "$env:WINDIR\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe",
    [string]$OutputDirectory = ""
)
$ErrorActionPreference = 'Stop'
# $PSScriptRoot is empty in a param() default under Windows PowerShell 5.1.
if (-not $RepoPath) { $RepoPath = Split-Path -Parent $PSScriptRoot }
$repo = (Resolve-Path $RepoPath).Path
if (-not (Test-Path $MSBuildPath -PathType Leaf)) { throw "Install authorized VS2010/MSBuild 4.0 and integrated Xbox 360 XDK, or pass -MSBuildPath." }
if (-not (Test-Path (Join-Path $repo "Omni360.sln"))) { throw "RepoPath must point at the Omni360 checkout." }
Push-Location $repo
try {
    $sha = (git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $sha -notmatch '^[a-f0-9]{40}$') { throw "Cannot identify source commit." }
    $dirty = @(git status --porcelain --untracked-files=no)
    if ($LASTEXITCODE -ne 0 -or $dirty.Count -gt 0) { throw "Commit tracked source changes first in your isolated branch." }
    if (-not $OutputDirectory) { $OutputDirectory = Join-Path (Split-Path -Parent $repo) ("Omni360-candidate-" + $sha.Substring(0,12)) }
    if (Test-Path $OutputDirectory) { throw "Output directory already exists; choose a new directory." }
    $out = (New-Item -ItemType Directory -Path $OutputDirectory).FullName
    $xex = Join-Path $repo "Release\Omni360.xex"
    $started = [DateTime]::UtcNow
    $log = Join-Path $out "build.log"
    Write-Host "Building $sha via MSBuild (no deploy)..."
    & $MSBuildPath (Join-Path $repo "Omni360.sln") /t:Rebuild /p:Configuration=Release "/p:Platform=Xbox 360" /p:PostBuildEventUseInBuild=false /p:RunPostBuildEvent=Never /v:minimal /nologo "/flp:LogFile=$log;Verbosity=normal"
    $exit = $LASTEXITCODE
    if ($exit -ne 0) { throw "MSBuild failed (exit $exit). See $log. No candidate staged." }
    if (-not (Test-Path $xex -PathType Leaf)) { throw "Build exited but expected XEX missing." }
    if ((Get-Item $xex).LastWriteTimeUtc -lt $started) { throw "XEX is stale. No candidate staged." }
    $stream = [IO.File]::OpenRead($xex)
    try {
        $magic = New-Object byte[] 4
        if ($stream.Read($magic,0,4) -ne 4 -or [Text.Encoding]::ASCII.GetString($magic) -ne 'XEX2') {
            throw "Output does not have XEX2 magic."
        }
    } finally { $stream.Dispose() }
    $candidate = Join-Path $out 'Omni360.xex'
    Copy-Item -LiteralPath $xex -Destination $candidate
    $hash = Get-FileHash -Path $candidate -Algorithm SHA256
    @("Commit: $sha", "SHA256: $($hash.Hash)", "Bytes: $((Get-Item $candidate).Length)", "Build UTC: $([DateTime]::UtcNow.ToString('o'))", "Xbox hardware: NOT TESTED", "XEX magic check only; not a hardware validation.") | Set-Content -Encoding UTF8 (Join-Path $out "BUILD-INFO.txt")
    $pc = New-Item -ItemType Directory -Path (Join-Path $out "PC-Bridge")
    foreach ($name in @("OmniNetISO.py","START-OMNI-NETISO.cmd","README.md","test_bridge.py")) {
        Copy-Item -LiteralPath (Join-Path $repo "plugins\netiso\pc\$name") -Destination $pc.FullName
    }
    Copy-Item -LiteralPath (Join-Path $repo "docs\dev\TEST-ON-XBOX.md") -Destination $out
    Write-Host "Candidate staged at $out. Review runtime assets and logs; hardware NOT TESTED. No deployment performed."
} finally { Pop-Location }

# XDK-ready checklist

For a Windows PC with an authorized Visual Studio 2010 and Xbox 360 XDK.

## Install (one time)

1. Microsoft Visual Studio 2010 with **Visual C++** (Professional, Premium or Ultimate; any
   edition that installs the C++ compiler and MSBuild 4.0 VC targets).
   Check: `C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0\Microsoft.Cpp.Default.props`
   exists.
2. Official Microsoft Xbox 360 SDK (XDK), with its **Visual Studio 2010 integration**,
   normally at `C:\Program Files (x86)\Microsoft Xbox 360 SDK` (or set `%XEDK%`).
   Check: `...\MSBuild\Microsoft.Cpp\v4.0\Platforms\Xbox 360` exists.
3. Git for Windows and Windows PowerShell 5.1 (both already present on the pass 1 laptop).
4. Do not install or copy leaked SDK files. Do not install DashLaunch or the NetISO driver
   for this build; no console is needed to compile.

## Build (one command)

From the repo root, on a clean checkout of the branch commit:

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1
```

Optional overrides when paths differ:
`-VSInstallDir "<VS2010 root>" -VCTargetsPath "<...>\MSBuild\Microsoft.Cpp\v4.0" -XdkDir "<XDK root>" -MSBuildPath "<MSBuild.exe>" -OutputDirectory "<new folder>"`

The script prints MSBuild, Platform (`Xbox 360`), Configuration (`Release`),
`VCTargetsPath` and the XDK/platform paths, then runs solution Rebuild with post-build
deployment off. If a component is missing it stops with one `ERROR:` line naming it.

## Output folder must contain

`Omni360.xex` (fresh copy from `Release\Omni360.xex`), `BUILD-INFO.txt`, `build.log`,
`PC-Bridge\` (scripts, self-test CMD and README only), `TEST-ON-XBOX.md`, `XDK-READY.md`.

## Checks the script makes

- `Omni360.xex` was written during this run (not stale).
- First 4 bytes are `XEX2` (XEX2 magic).
- Title ID read from the XEX2 execution-info header equals `0xFFFF0360` (from
  `XboxTLS2.vcxproj`), recorded in `BUILD-INFO.txt`.
- `BUILD-INFO.txt` records commit, SHA256, size in bytes, XEX modified UTC time, title ID
  and build UTC time.

## Expected values once built

- Title ID: `0xFFFF0360` (must match; the script fails otherwise).
- Size and SHA256: not known before the build. Record them from `BUILD-INFO.txt` and compare
  `Get-FileHash Omni360.xex -Algorithm SHA256` with the SHA256 line; both must match the
  freshly built file. Any change to source or toolchain version changes the hash.
- XEX must not be an upstream binary: `BUILD-INFO.txt` commit must be this branch's commit.
- Runtime assets (fonts, Guide plugin) are embedded in `Omni360.xex` per `COMPILING.md`;
  no separate Media folder is copied by this script.

## After the build

Copy `Omni360.xex` to a separate folder on the console (for example
`Hdd1:\Apps\Omni360PluginPreview\Omni360.xex`) and follow `TEST-ON-XBOX.md`. Keep the
existing dashboard and `launch.ini`. A build is a candidate for hardware testing, not proof
that it runs or that NetISO works on BadAvatar/XeUnshackle.

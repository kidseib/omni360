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
3. Git for Windows and Windows PowerShell 5.1 on the build PC.
4. Do not install or copy leaked SDK files. Do not install DashLaunch or the NetISO driver
   for this build; no console is needed to compile.

## Build (one command)

From the repo root, on a clean checkout of the commit to build:

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1
```

Optional overrides when paths differ:
`-VSInstallDir "<VS2010 root>" -VCTargetsPath "<...>\MSBuild\Microsoft.Cpp\v4.0" -XdkDir "<XDK root>" -MSBuildPath "<MSBuild.exe>" -OutputDirectory "<new folder>"`

The script prints MSBuild, Platform (`Xbox 360`), Configuration (`Release`),
`VCTargetsPath` and the XDK/platform paths, then runs solution Rebuild with post-build
deployment off. If a component is missing it stops with one `ERROR:` line naming it.
The XboxTLS2 project excludes the console `Deploy` step for Release | Xbox 360, so MSBuild
does not try to copy the XEX to a console.

## Output folder contains

`Omni360.xex` (fresh copy from `Release\Omni360.xex`), `BUILD-INFO.txt`, `build.log`,
`PC-Bridge\` (5 files: `OmniNetISO.py`, `README.md`, `START-OMNI-NETISO.cmd`,
`TEST-OMNI-NETISO.cmd`, `test_bridge.py`), `TEST-ON-XBOX.md`, `XDK-READY.md`.

The distributed pass 7 package `omni360-pass7-xex.zip` holds `START-HERE.txt`,
`BUILD-INFO.txt`, `Omni360.xex`, `TEST-ON-XBOX.md`, `XDK-READY.md` and the same five
`PC-Bridge\` files. The package does not include `build.log`.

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
- XEX must not be an upstream binary: `BUILD-INFO.txt` commit must be the commit being built.
- Runtime assets (fonts, Guide plugin, music) are embedded in `Omni360.xex` per
  `COMPILING.md`; no separate Media folder is copied by this script.

## Pass 7 build record

Built on 2026-12-22 from commit `14b2b5394f0ace5296ee32e42252acc21610ec1f`
with Visual Studio 2010 Ultimate (VC++ 2010) and Xbox 360 XDK 2.0.21256.3:

- `Omni360.xex` — 18,337,792 bytes, SHA256
  `0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`
- First 4 bytes `XEX2`; Title ID `0xFFFF0360`.
- Xbox hardware: first console test on 2026-12-24 on `v0.41.0-plugin-preview.1`
  — **PASS**: the dashboard started, and Settings > Plugins shows the "Network
  games (NetISO)" toggle, which can be switched on and off. NetISO tile scan
  and launch, disabled-plugin block, offline check, SDK diagnostics, Example
  plugin and the rest of `TEST-ON-XBOX.md` are **NOT TESTED**.
- Published as preview release `v0.41.0-plugin-preview.1` (not signed for in-app
  updates): <https://github.com/kidseib/omni360/releases/tag/v0.41.0-plugin-preview.1>
- Master merged upstream 0.42.0-beta and then 0.43.0-beta (see
  `UPSTREAM-SYNC.md`). A new XEX was then built from merged `master` commit
  `6e7770e` as `0.43.0-plugin-preview.2`; see the next section.

## 0.43.0-plugin-preview.2 build record

Built on 2026-12-24 from fork `master` commit
`6e7770e3439211bf7b58d92bdf53e8e86f720fe3` with Visual Studio 2010 Ultimate
(VC++ 2010) and Xbox 360 XDK 2.0.21256.3 (MSBuild: 0 warnings, 0 errors;
clean tree; no source changes):

- `Omni360.xex` — 21,843,968 bytes, SHA256
  `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`
- First 4 bytes `XEX2`; Title ID `0xFFFF0360`.
- `BUILD-INFO.txt` commit matches `6e7770e`; version string
  `0.43.0-plugin-preview.2`.
- Xbox hardware: **NOT TESTED** for this build. The earlier pass 7 build
  (`v0.41.0-plugin-preview.1`) is the only one tested on Xbox so far
  (dashboard start and the Settings > Plugins toggle, 2026-12-24).
- Published as prerelease `v0.43.0-plugin-preview.2` (not signed for in-app
  updates): <https://github.com/kidseib/omni360/releases/tag/v0.43.0-plugin-preview.2>.
  The previous release `v0.41.0-plugin-preview.1` is unchanged.

## After the build

Copy `Omni360.xex` to a separate folder on the console (for example
`Hdd1:\Apps\Omni360PluginPreview\Omni360.xex`) and follow `TEST-ON-XBOX.md`. Keep the
existing dashboard and `launch.ini`. A build is a candidate for hardware testing, not proof
that it runs or that NetISO works on BadAvatar/XeUnshackle.

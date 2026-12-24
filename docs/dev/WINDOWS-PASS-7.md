# Windows pass 7 — toolchain installed and XEX built

Branch `windows/plugin-preview`. Result: Visual Studio 2010 Ultimate with Visual
C++ 2010 and the Xbox 360 XDK 2.0.21256.3 (Full) were installed on the Windows
build PC. `tools/build_plugin_preview.ps1` built a new `Release/Omni360.xex`
from commit `14b2b5394f0ace5296ee32e42252acc21610ec1f`. The build gate passed
(XEX2 magic, Title ID `0xFFFF0360`). Hardware is **not tested**; no console was
contacted.

## 1. Toolchain confirmation

Josh confirmed in plain words that the Xbox 360 XDK 2.0.21256.3 installer used
for this build is his own licensed copy, and said to get everything else needed
without more questions. The confirmation is recorded here for the pass rules.
No installer media, SDK files or licence keys are included in the repository.

### XDK file used

- Self-extracting installer: `XBOX360 SDK 21256.3.exe`
- Size: 1,526,672,200 bytes
- SHA256: `EFEC946C7B4436D53A6C41BB6BCFF8373387EC97557E92F0EF672C85EADC4BC7`
- Version 2.0.21256.3, Authenticode signature Valid (Microsoft Corporation).
- The earlier provenance note in `WINDOWS-PASS-6.md` is kept as history; this
  pass used the file on that confirmation.

## 2. Visual Studio 2010

- Installed Visual Studio 2010 Ultimate with Visual C++ 2010 on the Windows
  build PC; setup exit code 0, about 20 minutes.
- Verified: `...\Microsoft Visual Studio 10.0\VC\bin\cl.exe` (16.00.30319.01),
  `...\MSBuild\Microsoft.Cpp\v4.0\Microsoft.Cpp.Default.props` and the full
  VS2010 Ultimate components are present.
- Note: VS2010 Ultimate is used unactivated after install; no key was entered.

## 3. .NET Framework 2.0/3.5 and Xbox 360 XDK

- The first XDK installer attempt (`/U`) failed with exit code 1023 because
  .NET Framework 2.0/3.5 was not enabled (the XDK setup needs it). Enabled the
  Windows feature with `dism /Online /Enable-Feature /FeatureName:NetFx3 /All
  /NoRestart` (exit 0).
- Re-ran the XDK installer unattended: `"XBOX360 SDK 21256.3.exe" /U` (the
  unpacker's documented silent switch). Setup exit code 0.
- Installed: `C:\Program Files (x86)\Microsoft Xbox 360 SDK`,
  registry `HKLM\SOFTWARE\WOW6432Node\Microsoft\Xbox\2.0\SDK`
  (`InstalledVersion` 2,0,21256,3, `InstallType` Full), machine `XEDK` set to
  that folder.
- Verified files:
  - `C:\Program Files (x86)\Microsoft Xbox 360 SDK\include\xbox\xtl.h`
  - `C:\Program Files (x86)\Microsoft Xbox 360 SDK\bin\win32\imagexex.exe`
    (2.0.21256.0)
  - `C:\Program Files (x86)\Microsoft Xbox 360 SDK\lib\xbox\xboxkrnl.lib`
  - `C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0\Platforms\Xbox 360\`
    (15 entries, including `Microsoft.Cpp.Xbox 360.targets`).
- `setenv.cmd` is not present: this XDK 21256.3 layout puts the headers in
  `include\xbox`, tools in `bin\win32`, and registers `XEDK`; it has no
  `xdk\bin\win32\setenv.cmd` and the build does not need one.

## 4. Build script fixes for this toolchain

Committed on `windows/plugin-preview` before the successful build:

- `e20174f` `tools/build_plugin_preview.ps1`: add XDK `bin\win32`, `bin` and
  `bin\x64` to PATH.
- `4c06045` `tools/build_plugin_preview.ps1`: pass `/p:XDKInstallDir=<xdk root>`
  to MSBuild so its tool PATH includes the XDK `bin\win32` folder.
- `ea59369` `XboxTLS2.vcxproj`: call `"$(XDKInstallDir)\bin\win32\Bundler.exe"`
  with its full path in the font resource custom build step (the XDK MSBuild
  task environment did not resolve the bare name `bundler`).
- `14b2b53` `XboxTLS2.vcxproj`: exclude the console deploy step
  (`<ExcludedFromBuild>true</ExcludedFromBuild>` in the Release | Xbox 360
  `Deploy` item). The XDK `Deploy` target runs after `ImageXex` and tried
  `xbecopy` to a console; the build script's no-deploy goal needs this
  project setting.

Earlier attempts `candidate-pass7` … `candidate-pass7f` failed at these steps
and staged nothing. No source code other than the project/build-script setup
above was changed.

## 5. Build result

Command (clean tree at `14b2b53`):

```powershell
powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1 -OutputDirectory "<new output folder>"
```

The script staged:

- `Omni360.xex` — 18,337,792 bytes, SHA256
  `0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`
- First 4 bytes `XEX2`; Title ID `0xFFFF0360` (matches `XboxTLS2.vcxproj`).
- `BUILD-INFO.txt`, `build.log`, `PC-Bridge\`, `TEST-ON-XBOX.md`,
  `XDK-READY.md` are written in the same folder.
- Build script exit 0. The XEX was produced by this pass's MSBuild run (fresh
  timestamp), not copied from an upstream binary.

The pass 7 package `omni360-pass7-xex.zip` holds `START-HERE.txt`,
`BUILD-INFO.txt`, `Omni360.xex`, `TEST-ON-XBOX.md`, `XDK-READY.md` and
`PC-Bridge\` with `OmniNetISO.py`, `README.md`, `START-OMNI-NETISO.cmd`,
`TEST-OMNI-NETISO.cmd` and `test_bridge.py` (the build log was not included in
the package).

## 6. Gates and self-tests

- C++ host tests, compiled with VS2010 `cl.exe` (C++98-compatible settings);
  changed to MSVC because `g++` is not installed: "Launch provider tests
  passed", "Plugin host and diagnostic tests passed", exit 0.
- Python bridge tests: 14 tests, 2 skipped without an upstream source folder;
  with `NETISO_TEST_SOURCE` set to the verified pinned cache: 14 tests ran, OK,
  no skips, exit 0.
- `TEST-OMNI-NETISO.cmd`: PASS loopback server, synthetic mount/read and stop,
  exit 0. CLI self-test also PASS.
- Documentation link check `python tools/check_doc_links.py` run before commit
  with this file.

## 7. Not done / still open

- **Xbox hardware is NOT TESTED at pass 7.** No console was connected; no FTP
  deploy, no launch, no dashboard or `launch.ini` change. The first console
  test is in section 9.
- The VS2010 Ultimate install is not activated (evaluation; no key was
  supplied).
- No boot-dashboard overwrite and no Auto-Update claim was made.

## 8. After pass 7 — upstream sync (2026-12-23)

- Upstream `JustGillin/omni360` `master` (`3afd9d9`, version 0.42.0-beta) was
  merged into the plugin preview work. Fork `master` now has upstream
  0.42.0-beta plus the plugin work. See `UPSTREAM-SYNC.md`.
- `CURRENT_VERSION` is `0.42.0-plugin-preview.1` on the merged branch.
- The pass 7 XEX was built from `14b2b53`, before that merge, so it does not
  contain the 0.42.0-beta features (library cache off the UI thread, Store
  version details and DLC, dev/beta builds, new ports, themes and background
  music).
- The sync PC has no Visual Studio 2010 or Xbox 360 XDK, so no new XEX was
  built after the merge. Build one from `master` with
  `tools\build_plugin_preview.ps1` on the XDK PC and record its SHA256 the same
  way.
- Pass 7 XEX was not tested on Xbox hardware at that time; see section 9.

## 9. Console test — 2026-12-24

Josh tested preview release `v0.41.0-plugin-preview.1` on his real Xbox 360:
`Omni360.xex`, 18,337,792 bytes, SHA256
`0d4a89838459f1ff74a95b7029d26a199a5b5ae704b0f34d33a1b126ad5f66f3`, built from
`14b2b53`.

Confirmed:
- **PASS** — the dashboard started (`v0.41.0-plugin-preview.1`).
- **PASS** — Settings > Plugins shows the "Network games (NetISO)" toggle.
- **PASS** — the toggle can be switched on and off.

Not confirmed or not tested:
- No game was launched through a NetISO tile.
- No SDK diagnostics result was reported.
- NetISO tile scan and launch, disabled-plugin block, offline check, SDK
  diagnostics, Example plugin, toggle persistence after relaunch, local game
  launch, Storage exclusion, local-copy preference, server-off behavior, PC
  bridge against the console, and the rest of `TEST-ON-XBOX.md` are
  **NOT TESTED**.

No Xbox files, `Hdd1:` apps, `launch.ini`, DashLaunch or BadAvatar files were
changed; Josh installs the XEX by hand.

## 10. After pass 7 — upstream 0.43.0-beta sync (2026-12-24)

- Upstream `JustGillin/omni360` `master` (`b7fd1a9`, version 0.43.0-beta, 6
  commits after `3afd9d9`) was merged into fork `master`. See
  `UPSTREAM-SYNC.md`.
- `CURRENT_VERSION` is `0.43.0-plugin-preview.2`.
- The only conflict was `src/settings.h` (version line); all plugin work and
  docs are kept.
- No new XEX was built on the sync PC: ErrorPC has no Visual Studio 2010 and
  no Xbox 360 XDK, and `tools\build_plugin_preview.ps1` stops with
  `ERROR: Missing Microsoft Visual Studio 2010 with Visual C++`. The 0.43
  fixes (Home camera reset after suspend, Files merge folders) and the plugin
  work are in `master`. Josh then built the XEX on the build PC; see
  section 11.
- The hardware test above is for the pass 7 XEX only. The 0.43 build is
  **NOT TESTED** on Xbox (section 11).

## 11. New build from master — 0.43.0-plugin-preview.2 (2026-12-24)

Josh built `Omni360.xex` from fork `master` commit
`6e7770e3439211bf7b58d92bdf53e8e86f720fe3` on the build PC
(`DESKTOP-LVRBHCQ`) with Visual Studio 2010 Ultimate (VC++ 2010) and Xbox 360
XDK 2.0.21256.3. The merged source compiled clean on the first attempt:
MSBuild exit 0, 0 Warning(s), 0 Error(s), no source changes, no deploy, no
console contact. Version string: `0.43.0-plugin-preview.2` (from
`src/settings.h`).

Build result (`BUILD-INFO.txt` and the XEX agree with the commit above):

- `Omni360.xex` — 21,843,968 bytes, SHA256
  `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`
- First 4 bytes `XEX2`; Title ID `0xFFFF0360` (matches `XboxTLS2.vcxproj`).
- `BUILD-INFO.txt` records commit `6e7770e...`, the same SHA256 and size,
  XEX modified UTC 2026-12-24T08:49:15Z, build UTC 2026-12-24T08:49:16Z,
  Title ID `0xFFFF0360`, and `Xbox hardware: NOT TESTED`. The XEX is
  compressed, so the version string is not plain text inside the file; it
  comes from `CURRENT_VERSION` in `src/settings.h` at `6e7770e`.
- The XEX is larger than the pass 7 build (21.8 MB against 18.3 MB) because
  the 0.42.0-beta and 0.43.0-beta syncs added code and data.

Gates run on the build PC (logs under
`C:\work\omni360-build\testlogs\plugin-preview2-*`):

- C++ host tests with VS2010 `cl.exe`: `launch_provider_test` and
  `plugin_host_test` pass ("Launch provider tests passed", "Plugin host and
  diagnostic tests passed"), exit 0.
- PC bridge tests with Python 3.12 and `NETISO_TEST_SOURCE` set: 14 tests,
  OK, exit 0. `python OmniNetISO.py --self-test`: PASS, exit 0.
- `python tools/check_doc_links.py`: all links in 44 Markdown files resolve.

Release: published as prerelease `v0.43.0-plugin-preview.2` at
<https://github.com/kidseib/omni360/releases/tag/v0.43.0-plugin-preview.2>
with assets `Omni360.xex` and `BUILD-INFO.txt`, tag on `6e7770e`. It is not
signed for in-app updates. The previous release `v0.41.0-plugin-preview.1`
is unchanged.

Hardware test: **NOT TESTED** for this build. No Xbox 360 has run
`v0.43.0-plugin-preview.2` yet. The only Xbox test so far is section 9 on
the pass 7 build (`v0.41.0-plugin-preview.1`): the dashboard started, and
the Settings > Plugins "Network games (NetISO)" toggle switches on and off.
That build has the same plugin code. NetISO tile scan and launch, NetISO
driver setup, disabled-plugin block, offline check, SDK diagnostics result,
Example plugin, toggle persistence, local game launch, Storage exclusion,
local-copy preference, server-off behavior, PC bridge against the console,
and the 0.43 fixes (Home camera reset after suspend, Files merge folders)
are **NOT TESTED** on Xbox.

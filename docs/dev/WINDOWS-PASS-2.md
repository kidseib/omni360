# Windows pass 2 — PC bridge simplification, build readiness, plugin review

Branch `windows/plugin-preview`, base `d439e6c` (pass 1). No push was attempted.
No XEX was produced: Visual Studio 2010 and the authorized Xbox 360 XDK are not installed
on this laptop. No console was contacted or changed.

## 1. PC NetISO bridge (0.2.0-preview)

`plugins/netiso/pc/OmniNetISO.py` (GUI and error messages) and `README.md` / `test_bridge.py`.

- Window is smaller: **Games folder** + **Browse**, **Xbox IP**, **Xbox FTP password**
  (optional, blank = default `xboxftp`), **Games found: N** list, one status line, one
  **Start** / **Stop** button, and a small log. The FTP username field and sync checkbox
  were removed (the GUI always syncs as the default `xboxftp` unless a password is typed).
- `settings.json` stores folder, IP, user and sync; **never** a password. The saved folder
  and IP are filled in on start, and the saved folder is scanned automatically so the game
  list appears without typing anything.
- Browse scans only the chosen folder (subfolders included) and lists the supported tiles
  it found. Start scans the same folder if needed, syncs launchers and serves.
- Plain one-sentence errors with the next step: folder gone, not a private IPv4 address,
  missing/invalid pinned NetISO files, no games found, Xbox timeout (not reachable or
  firewall), connection refused, FTP login refused, FTP sync failed, port 4323 busy.
  A firewall hint appears after 15 s if no console has connected yet.
- CLI kept: `--root` (repeatable), `--console`, `--ftp-user`, `--serve-only`,
  `--netiso-source`. No admin rights, no driver install, no scan outside given folders,
  no game launching, no WAN exposure. `start_bridge` prepares the pinned modules once and
  reuses them for tile files and the server.
- AGPL-3.0 and NetISO Manager GPL-3.0 attribution unchanged (pinned upstream files).

## 2. Build readiness (VS2010 + XDK)

Cause of pass 1 `error MSB4019: The imported project "C:\Microsoft.Cpp.Default.props" was
not found`: with `VCTargetsPath` unset (bare Framework MSBuild), the project import
`$(VCTargetsPath)\Microsoft.Cpp.Default.props` resolved to `C:\Microsoft.Cpp.Default.props`.

- `XboxTLS2.vcxproj`, `GuidePlugin/Omni360Guide.vcxproj`, `Common/AtgFramework2010.vcxproj`:
  added a `VCTargetsPathFallback` PropertyGroup before the `Microsoft.Cpp.Default.props`
  import that uses `$(MSBuildExtensionsPath32)\Microsoft.Cpp\v4.0` when `VCTargetsPath` is
  empty. Files remain valid UTF-8 with BOM XML.
- `tools/build_plugin_preview.ps1` rewritten:
  - Detects MSBuild 4.0 (`WINDIR` Framework/Framework64, or `-MSBuildPath`), VS2010 install
    (registry HKLM/HKCU 32/64 views via `InstallDir`, `%VSINSTALLDIR%`, Program Files
    `Microsoft Visual Studio 10.0`, or `-VSInstallDir`; no hardcoded drive), VC targets
    (`Microsoft.Cpp.Default.props` under `-VCTargetsPath`, `%VCTargetsPath%`, Program Files
    (x86)/(64) `MSBuild\Microsoft.Cpp\v4.0`, or VS root's sibling `MSBuild\Microsoft.Cpp\v4.0`),
    XDK (`-XdkDir`, `%XEDK%`, registry, standard `Microsoft Xbox 360 SDK`, or `-XdkDir`), and
    the XDK's VS2010 platform folder `...\Platforms\Xbox 360`.
  - Prints `MSBuild:`, `Platform: Xbox 360 | Configuration: Release`, VS2010 root,
    VCTargetsPath, XDK and platform folder before running.
  - Missing parts stop with one `ERROR:` line naming the missing component (no MSB stack).
  - Runs solution Rebuild Release | Xbox 360 with `/p:VCTargetsPath=...`,
    `PostBuildEventUseInBuild=false`, `RunPostBuildEvent=Never`, and sets `XEDK` /
    `VCTargetsPath`; no deploy, FTP, launch or console connection.
  - Requires a clean tracked tree, writes `build.log`, checks fresh `Release\Omni360.xex`,
    XEX2 magic, reads Title ID from XEX2 execution info (key `0x00040006`, offset +12) and
    compares it to `<TitleID>` in `XboxTLS2.vcxproj` (`0xFFFF0360`), stages `Omni360.xex`,
    `BUILD-INFO.txt` (commit, SHA256, bytes, XEX time, title ID), `build.log`, `PC-Bridge/`,
    `TEST-ON-XBOX.md`, `XDK-READY.md`.

Detection evidence on this laptop (no VS2010/XDK):

```text
MSBuild: C:\Windows\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe
Platform: Xbox 360 | Configuration: Release
ERROR: Missing Microsoft Visual Studio 2010 with Visual C++ (Microsoft.Cpp.Default.props not found in C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0); install VS2010 with Visual C++ or pass -VCTargetsPath.
```

With a temporary fake VC targets folder:

```text
ERROR: Missing Microsoft Xbox 360 SDK (XDK): not found in %XEDK%, the registry or C:\Program Files (x86)\Microsoft Xbox 360 SDK; install the authorized XDK with its VS2010 integration or pass -XdkDir.
```

With a fake XDK folder too:

```text
ERROR: Missing Xbox 360 MSBuild integration for VS2010 (...\tmp-fake\msbuild\Microsoft.Cpp\v4.0\Platforms\Xbox 360 not found); reinstall the authorized Xbox 360 XDK's Visual Studio 2010 integration.
```

With fake VC targets + fake platform folder + fake XDK, all checks pass, paths print, and
the script stops at the clean-tree gate: `ERROR: Commit tracked source changes first in your
isolated branch.` The Title ID parser was separately run on a synthetic XEX2 header and
returned `0x1234ABCD`; the real build path after that point has not run.

## 3. Plugin/SDK review (no XDK compiler)

Checked `plugins/sdk/PluginHost.h`, `PluginRegistry.h`, `LaunchProvider.h`,
`plugins/diagnostics/DiagnosticsPlugin.h`, `plugins/netiso/NetIsoLaunchProvider.h`,
`src/Launch.cpp`/`.h`, and `src/main.cpp` Settings > Plugins and launch callers.

Fixed:

- **Provider guard bypass in `LaunchApp`**: Files browser (A on .xex/.xbe) and the apps
  shelf `PlayApp` called `LaunchApp` directly, so a launcher tile inside `Hdd1:\NetISO`
  could start while the netiso plugin was disabled or blocked. Added
  `PluginLaunchBlockReasonForPath` in `Launch.cpp`/`Launch.h`, applied the same provider
  preflight inside `LaunchApp` (blocks blocked tiles, allows only the exact
  `plan.executable` for `LaunchDefaultXex`, and takes the provider path), and added the
  clear "Plugin launch blocked" message in `PlayApp` and Files A-launch in `main.cpp`.
- `ParentFolderOfFile` length guard corrected to accept any non-root parent (`D:\X`), so a
  short managed path cannot skip the preflight.

Checked with no clear bug found (not refactored):

- C++98: headers compile clean under `g++ -std=c++98 -Wall -Wextra -Werror -pedantic`;
  designated/aggregate init, no C++11 constructs, no variable-length arrays.
- Includes: `LaunchProvider.h` pulls `<stddef.h>`/`<string.h>`; `PluginRegistry.h` and
  `DiagnosticsPlugin.h` get the string functions through it and compile standalone.
- Initialisation order: `g_pluginState`/`g_pluginSettings` are function-local statics in
  `Launch.cpp`/`main.cpp`; plugin array is built on first use; no static-order dependency.
- Settings read/write: `ApplyPluginSettings` runs before UI/plugin use; plugin toggle writes
  `settings.txt` first, then applies; diagnostic count/disable checks match `settings.txt`;
  the Settings > Plugins page reads the same state.
- Provider guard paths: `LaunchInstalledGame` block and default-xex paths return; multiple
  claims block; `NetIsoProvider` blocks root, nested, invalid paths, missing cfg/xex;
  `LaunchPackage` path is not reachable for a folder-managed tile.
- Trainer bypass: applied only to `IsPluginManagedGame`; managed default-xex returns before
  `StartTrainerFor`; blocked tiles return before it. `DiagnosticsPlugin` text matches its
  five path checks.
- Desktop assumptions: plugin/SDK headers use only standard C string/size types and console
  paths; no host filesystem, registry, environment or threading API.

Not compiled here: `src/Launch.cpp`, `src/main.cpp` and the vcxproj build need the XDK/VS2010.

## 4. XDK-ready checklist

`docs/dev/XDK-READY.md`: what to install (VS2010 C++ + authorized XDK with VS2010
integration, `%XEDK%` or default path), the one command
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1`, output contents,
XEX2 magic check, Title ID `0xFFFF0360`, and that size/SHA256 are recorded in
`BUILD-INFO.txt` after the build (none exist before a real build).

## Test results

| Test | Result |
| --- | --- |
| `py_compile OmniNetISO.py test_bridge.py` | PASS |
| `python -m unittest -v test_bridge` (no source) | PASS: 12 passed, 1 skipped (integration) |
| Same with `NETISO_TEST_SOURCE` pinned upstream files (hashes re-verified) | PASS: 13/13 |
| C++98 host tests `launch_provider_test.cpp`, `plugin_host_test.cpp` (w64devkit GCC 16.2.0, `-std=c++98 -Wall -Wextra -Werror -pedantic`) | PASS (compile + run) |
| ASan/UBSan host tests | SKIPPED: MinGW toolchain has no libasan/libubsan |
| XML well-formed/BOM check on the three edited vcxproj | PASS |
| `python tools/check_doc_links.py` | PASS (31 Markdown files) |
| Build script real detection on this machine | PASS: clear one-line VS2010 missing error |
| Build script with fake VS2010/XDK/platform folders | PASS up to clean-tree check |
| XEX Title ID parser on synthetic XEX2 | PASS (`0x1234ABCD`) |
| GUI smoke via `START-OMNI-NETISO.cmd` with temporary profile and synthetic folder | PASS: 620x520, saved folder/IP prefilled, "Games found: 1", synthetic tile listed, settings.json has no password; **Start not pressed**, no Xbox |
| Real VS2010 + XDK build / XEX2 magic / SHA256 | SKIPPED/FAIL: VS2010 + XDK not installed; no XEX exists |
| Hardware run | SKIPPED: no console connected; no hardware claims |

Test logs and the GUI smoke screenshot are in the build logs folder on the build laptop.

## Remaining blockers

1. Authorized Visual Studio 2010 with Visual C++ and the official Xbox 360 XDK are not
   installed on this laptop; the script now proves detection and will build in one command
   when they are installed.
2. GitHub account `ErrorSeib` has pull-only access to `kidseib/omni360`: branch commit is
   local only, no push/PR.
3. No hardware test: NetISO on BadAvatar/XeUnshackle and the built dashboard remain
   unverified until Josh builds and tests on the console.

## Next step for Josh

Install VS2010 C++ and the authorized XDK with VS2010 integration, check out this branch
commit on a clean tree, and run
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1`.

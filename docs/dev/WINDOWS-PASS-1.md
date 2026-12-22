# Windows pass 1 handoff — plugin preview

Date: 2026-12-22. Branch: `windows/plugin-preview`, based on `experimental/plugin-sdk` at
`54368d22bb0cee33997ef9fe75780c81943f095c` (clean tree, recorded with `git status --short` empty).

**No XEX was built on this machine.** The authorized Xbox 360 toolchain is not installed.
No hardware test was run. The original dashboard was not touched.

## 1. Toolchain probe (this laptop)

Machine: Windows 10 IoT Enterprise LTSC, Intel Core i5-4200U (2 cores), 16 GB RAM.

| Component | Result |
|---|---|
| `vswhere.exe` | Not installed (`C:\Program Files (x86)\Microsoft Visual Studio\Installer` missing). |
| Visual Studio 2010 | Not installed. `C:\Program Files (x86)\Microsoft Visual Studio 10.0` missing; no VS 9.0/10.0/2017+ directories. No uninstall entries for Visual Studio. |
| MSBuild 4.0 (`v4.0.30319`) | The .NET Framework `MSBuild.exe` exists, but the Visual C++ targets do not (`C:\Program Files (x86)\MSBuild\Microsoft\VisualStudio\v4.0` and the VS2010 `Microsoft.Cpp.Default.props` are missing). It cannot build `.vcxproj` files. |
| Xbox 360 XDK | Not installed. `C:\Program Files (x86)\Microsoft Xbox 360 SDK` missing, no `HKLM\SOFTWARE\Microsoft\Xbox 360 SDK` or WOW6432Node key, no `Xbox 360` MSBuild platform targets. The solution and projects do list `Release|Xbox 360` / `Release Retail|Xbox 360` configurations, as upstream expects. |
| Windows SDK | Not installed (`C:\Program Files (x86)\Windows Kits` missing). |
| MSVC `cl` | Not available. |
| `g++` | Not preinstalled. Used a portable free MinGW-w64 (w64devkit 2.12.1, GCC 16.2.0) from the temp folder for host tests only. |
| Present tools | Git 2.56.0, GitHub CLI 2.106.1 (logged in as `ErrorSeib`, scopes `repo`, `workflow`, `read:org`, `gist`), Python 3.15.2 with Tk 9.0, Windows PowerShell 5.1, .NET Framework MSBuild 4.0, 7-Zip. |

### Exact blocker for the XEX

1. **Visual Studio 2010 with Visual C++** (Professional, Premium or Ultimate; any edition that
   installs the C++ compiler and MSBuild 4.0 VC targets). Needed files include
   `C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0\Microsoft.Cpp.Default.props`,
   `cl.exe`, the Xbox 360 compiler/deployment targets and the `bundler` tool from the XDK.
   Licence: Microsoft Visual Studio 2010 licence (retail or MSDN/subscription).
2. **Microsoft Xbox 360 SDK (XDK)** integrated with that VS2010 install, typically under
   `C:\Program Files (x86)\Microsoft Xbox 360 SDK`. The project links XDK libraries
   (`xapilib.lib`, `d3d9.lib`, `d3dx9.lib`, `xgraphics.lib`, `xboxkrnl.lib`, `xnet.lib`,
   `xaudio2.lib`, `xact3.lib`, `x3daudio.lib`, `xmcore.lib`, `xbdm.lib`, `xavatar2.lib`,
   `xuihtml.lib`, `xuirun.lib`, `xuirender.lib`, `xuivideo.lib`, `xmedia2.lib`) and the XDK
   MSBuild `Xbox 360` platform targets. Licence: Microsoft Xbox 360 developer programme /
   authorized XDK licence. **Do not** use leaked SDK archives or repack an upstream XEX.

No XEX exists in this pass, so there is no XEX2 magic, size, title ID, timestamp or SHA256
to report. The blocker is the missing toolchain above.

## 2. Build script run

Ran `tools/build_plugin_preview.ps1` in Windows PowerShell 5.1 with `-OutputDirectory
C:\work\omni360-build\candidate-blocked` on a clean checkout of `c50e4dc833fb653d71c448ba38e82a0cb7f6ca51`.

- First run exposed a script bug: `$PSScriptRoot` is empty in a `param()` default under
  PowerShell 5.1, so `Split-Path -Parent $PSScriptRoot` failed before MSBuild was called.
  Fixed by resolving the default in the script body. Committed in `c50e4dc`.
- Second run reached MSBuild and failed with exit 1:
  `GuidePlugin\Omni360Guide.vcxproj(14,3): error MSB4019: The imported project
  "C:\Microsoft.Cpp.Default.props" was not found.` No candidate was staged.
  Full log: `C:\work\omni360-build\candidate-blocked\build.log`.

Project fixes needed after the toolchain is installed: none known. The script correctly
refuses to stage a stale or non-XEX2 file and turns off post-build deployment.

## 3. Code review and fixes in this pass

Reviewed `src/main.cpp` (Settings page mapping, sidebar sections, focus clamping after a
rebuild, `ApplyPluginSettings` called right after `WriteNewUserDefaults`, toggle persistence
in `settings.txt`, `SettingsOutcome` paths, diagnostics button visibility), `src/Launch.cpp`
and `Launch.h` (provider guard before trainer/overrides, `LaunchInstalledGame` re-check,
normal local launch path), `plugins/sdk/*`, `plugins/PluginRegistry.h`,
`plugins/diagnostics/DiagnosticsPlugin.h`, `plugins/netiso/NetIsoLaunchProvider.h`, and the
Python bridge.

Confirmed correct by reading (not compiled without XDK):

- Settings ▸ Plugins is the 7th Settings section; sidebar navigation uses
  `SETTINGS_SECTION_COUNT` and the section name is `Plugins`.
- Plugin toggles default to off, persist as `plugin-netiso: ` / `plugin-diagnostics: ` in
  `settings.txt`, and `ApplyPluginSettings()` runs after `WriteNewUserDefaults()` at start.
- After a toggle, the page rebuild clamps focus to the new control count, so focus returns
  to the checkbox when the Run test button disappears.
- Run test is only added when the plugin is enabled and has a diagnostic; `RunDiagnostic`
  still refuses when disabled.
- Library launch blocks managed NetISO tiles clearly when disabled, when the folder is not
  a direct tile, when `netiso.cfg` is missing, or when `default.xex` is missing; local
  unmanaged folders are `NotHandled` and keep the normal launch path. Managed tiles skip
  `ConfirmTrainerLaunch` and the executable override in `LaunchInstalledGame`.
- `launch.ini` and third-party modules are not touched.

Fixed:

- `src/main.cpp`: the SDK diagnostic now logs its full message as well as PASS/FAIL and
  flushes the log before showing the result dialog (it previously logged only PASS/FAIL).
- `plugins/diagnostics/DiagnosticsPlugin.h`: added the fifth path-safety check
  (`Hdd1:\Games\..\Example`) that the PASS text already claimed.
- `tools/build_plugin_preview.ps1`: fixed the empty `$PSScriptRoot` default described above.
- `plugins/netiso/pc/OmniNetISO.py`: the GUI now checks that the chosen folder exists and
  that the Xbox address is a private LAN IPv4 address before it saves preferences or
  starts a worker, and shows the exact error in the status line and log.
- `plugins/netiso/pc/test_bridge.py`: added a test that saved preferences never contain a
  password.
- `plugins/netiso/pc/README.md`, `docs/Setup Guide.md`, `docs/dev/TEST-ON-XBOX.md`:
  documented BadAvatar/XeUnshackle findings and the new bridge validation; test count
  updated to 11.

## 4. NetISO PC bridge and BadAvatar/XeUnshackle

Bridge: one CMD launcher plus one Python file. Josh picks one game folder (browse or type),
enters the Xbox private IPv4 and optional FTP credentials (defaults `xboxftp` / `xboxftp`),
clicks **Start & Sync**. It scans only the chosen folder, downloads the pinned NetISO
Manager files with SHA-1 git-blob verification, uploads launcher tiles to `Hdd1:\NetISO`
without overwriting or deleting anything, and serves only the chosen Xbox IP on the PC's
LAN interface. It saves folder, IP, username and sync choice only, never the password. It
does not install drivers, edit `launch.ini`, touch Aurora, open firewall ports, use SMBv1,
or launch games.

Compatibility facts (sources: NetISO Manager README, ConsoleMods NetISO wiki, XeUnshackle
README):

- **Known:** NetISO Manager says it is for RGH/JTAG with DashLaunch and Aurora 0.7b, needs
  cOz's `NetISO.xex` 1.0, and its only reported test is a Trinity on 17559 with Aurora
  0.7b.2. XeUnshackle applies the RGH/JTAG hypervisor and kernel patch set and loads
  DashLaunch plugins from `launch.ini`. The ConsoleMods wiki lists DashLaunch with
  RGH/JTAG **or XeUnshackle** as the requirement for cOz's NetISO plugin, and warns about
  conflicts with plugins such as `xbdm.xex` and some games failing.
- **Unverified:** NetISO Manager's own launcher and server have no published test on
  BadUpdate, ABadAvatar or XeUnshackle. No hardware test was run here.
- **Must be tested on Josh's console:** that NetISO 1.0 loads in a free DashLaunch plugin
  slot, that a stamped tile mounts and plays with live PC disc reads, that Guide returns
  to the dashboard, and that a local game still starts. Do not install DashLaunch or any
  plugin into the NAND on a BadUpdate/XeUnshackle console.

## 5. Test results

| Test | Result | Notes |
|---|---|---|
| `g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/launch_provider_test.cpp` + run | PASS | GCC 16.2.0 (w64devkit 2.12.1); "Launch provider tests passed". |
| `g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/plugin_host_test.cpp` + run | PASS | "Plugin host and diagnostic tests passed". |
| Same two tests with `-fsanitize=address,undefined` | SKIPPED | This MinGW build has no `libasan`/`libubsan` runtime. |
| `python -m unittest -v test_bridge` (no `NETISO_TEST_SOURCE`) | PASS | 10 ok, 1 integration skipped. |
| `NETISO_TEST_SOURCE=<pinned app folder> python -m unittest -v test_bridge` | PASS | 11 ok, including loopback protocol mount/read against pinned upstream modules. Pinned files fetched to a temp folder and hash-verified; not included in the deliverable. |
| `python tools/check_doc_links.py` | PASS | All links in 30 Markdown files resolve. |
| `python -m py_compile OmniNetISO.py test_bridge.py` | PASS | |
| GUI smoke (`python OmniNetISO.py` via `START-OMNI-NETISO.cmd`) | PASS (smoke only) | Window titled "Omni NetISO 0.1.0-preview" opened at 680x550 with folder/IP fields, FTP username pre-filled `xboxftp`, password masked, sync checkbox on, Start & Sync, disabled Stop, status line and empty log. Closed cleanly. Start/Sync itself was not clicked. |
| MSBuild Xbox 360 build | FAIL (blocked) | Missing VS2010 C++ targets and official XDK, as above. |
| XEX2 magic check | NOT REACHED | No XEX. |
| On-console tests | NOT TESTED | No Xbox here. |

## 6. Branch and PR status

Branch `windows/plugin-preview` is committed locally and ready. Push to
`https://github.com/kidseib/omni360.git` was denied: `remote: Permission to
kidseib/omni360.git denied to ErrorSeib.` (`HTTP 403`). `gh api repos/kidseib/omni360`
reports the authenticated account `ErrorSeib` has `pull=true`, `push=false`,
`admin=false`; `ErrorSeib/omni360` does not exist. No PR could be opened.

To finish: grant `ErrorSeib` write access to `kidseib/omni360` (or authenticate as
`kidseib`), then run from `C:\work\omni360`:

```sh
git push -u origin windows/plugin-preview
gh pr create --repo kidseib/omni360 --base experimental/plugin-sdk \
  --head windows/plugin-preview --title "Windows pass 1: plugin preview fixes and handoff" \
  --body-file <path-to-PULL-REQUEST.md>
```

Never push to `master`.

## 7. Next steps for Josh

1. Install authorized Visual Studio 2010 (with C++) and the licensed Xbox 360 XDK, then run
   `powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1` on a clean
   checkout of the PR commit. Fix any XDK/toolset errors that appear and record the XEX
   size, timestamp, title ID and SHA256.
2. On the console, follow `docs/dev/TEST-ON-XBOX.md`: keep the existing dashboard and
   `launch.ini` untouched, run the XEX from a separate folder, check Settings ▸ Plugins
   toggles, persistence, the Run test dialog and log, and local game launch first.
3. Only after that, test the PC bridge with one owned game and a separately known-good
   NetISO setup. Record PASS/FAIL/NOT TESTED for each checklist item.

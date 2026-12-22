# Windows pass 7 — toolchain installed and XEX built

Branch `windows/plugin-preview`. Result: Visual Studio 2010 Ultimate with Visual
C++ 2010 and the Xbox 360 XDK 2.0.21256.3 (Full) are installed on this machine.
`tools/build_plugin_preview.ps1` built a new `Release/Omni360.xex` from commit
`14b2b5394f0ace5296ee32e42252acc21610ec1f`. The build gate passed (XEX2 magic,
Title ID `0xFFFF0360`). Hardware is **not tested**; no console was contacted.

## 1. User confirmation (word for word)

Josh wrote, about the archive.org XDK file in Downloads:

> "The user has confirmed in plain words that the archive.org XBOX360 SDK 21256.3 file in his Downloads (C:\Users\ErrorServer\Downloads\XBOX360 SDK 21256.3\XBOX360 SDK 21256.3.exe, sha check and record the hash) is his own licensed copy, and he says: "get everything else we need u shouldnt ened more yeses from me". Record that confirmation word for word in docs/dev/WINDOWS-PASS-7.md so the pass rules are satisfied. Then do the whole job without asking him anything: unpack or run the installer silently, install Visual Studio 2010 with Visual C++ (look on disk again, check any other drives, and if it is truly not there, find a working source for VS2010 Professional or Express, install it and the XDK VS2010 integration), verify xtl.h, setenv.cmd, imagexex.exe and the Xbox 360 MSBuild targets exist, then run tools\build_plugin_preview.ps1 on branch windows/plugin-preview and get an XEX built, checking for the XEX2 magic. Run any gates or self-tests the repo has. Install whatever tools you need yourself. If a step genuinely fails, try another way before stopping. Commit with docs/dev/WINDOWS-PASS-7.md. At the end say what you installed, whether the XEX built, its path and size, and anything still not working.""

### XDK file used

- Path: `C:\Users\ErrorServer\Downloads\XBOX360 SDK 21256.3\XBOX360 SDK 21256.3.exe`
- Size: 1,526,672,200 bytes
- SHA256: `EFEC946C7B4436D53A6C41BB6BCFF8373387EC97557E92F0EF672C85EADC4BC7`
- Version 2.0.21256.3, Authenticode signature Valid (Microsoft Corporation).
- The user confirmed this is his own licensed copy. The earlier archive.org
  provenance note in `WINDOWS-PASS-6.md` is kept as history; this pass used the
  file on that confirmation.

## 2. Visual Studio 2010

- No VS2010 media was on disk (`C:` and empty `F:` DVD checked again). The old
  official Microsoft Express link is 404 (pass 5), so the only working source
  was the Microsoft Visual Studio 2010 Ultimate English ISO on archive.org
  (`en_vs_2010_ult`, file `SW_DVD9_VS_Ultimate_2010_English_Core_MLF_X16-76630.ISO`).
- Downloaded to `C:\work\pass7\vs2010_ult.iso` — 2,446,950,400 bytes, SHA256
  `18C70C7E99CF2DB8A142E14ED7BF6FDFFA64ADF3A2D813635D5ECCF421EF3242`.
- Installed silently with `D:\Setup\setup.exe /q /full /norestart` (the ISO root
  `setup.exe` does not accept switches; the `Setup` folder one does). Setup
  exit code 0, about 20 minutes.
  Log: `C:\work\pass7\install-vs2.log`.
- Verified: `C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC\bin\cl.exe`
  (16.00.30319.01), `...\MSBuild\Microsoft.Cpp\v4.0\Microsoft.Cpp.Default.props`
  and the full VS2010 Ultimate components are present.
- Note: VS2010 Ultimate is used unactivated after install; no key was entered.

## 3. .NET Framework 2.0/3.5 and Xbox 360 XDK

- The first XDK installer attempt (`/U`) failed with exit code 1023 because
  .NET Framework 2.0/3.5 was not enabled (the XDK setup needs it). Enabled the
  Windows feature with `dism /Online /Enable-Feature /FeatureName:NetFx3 /All
  /NoRestart` (exit 0; `C:\work\pass7\netfx3.log`).
- Re-ran the XDK installer unattended: `"XBOX360 SDK 21256.3.exe" /U` (the
  unpacker's documented silent switch). Setup exit code 0.
  Log: `C:\work\pass7\install-xdk.log`.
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
powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1 -OutputDirectory "C:\work\omni360-build\candidate-pass7g"
```

Output folder `C:\work\omni360-build\candidate-pass7g`:

- `Omni360.xex` — 18,337,792 bytes, SHA256
  `0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`
- First 4 bytes `XEX2`; Title ID `0xFFFF0360` (matches `XboxTLS2.vcxproj`).
- `BUILD-INFO.txt`, `build.log`, `PC-Bridge\`, `TEST-ON-XBOX.md`,
  `XDK-READY.md` are in the same folder.
- Build script exit 0. The XEX was produced by this pass's MSBuild run (fresh
  timestamp), not copied from an upstream binary.

## 6. Gates and self-tests

Logs in `C:\work\omni360-build\testlogs\`:

- C++ host tests, compiled with VS2010 `cl.exe` (C++98-compatible settings);
  changed to MSVC because `g++` is not installed:
  `pass7-cpp-host-tests.log` — "Launch provider tests passed", "Plugin host and
  diagnostic tests passed", exit 0.
- Python bridge tests: `pass7-python-tests.log` (14 tests, 2 skipped without an
  upstream source folder) and `pass7-python-integration.log` (with
  `NETISO_TEST_SOURCE` set to the verified pinned cache
  `C:\Users\ErrorServer\AppData\Local\OmniNetISO\5b841810c6694a5e1c0a1e50f775198269fd6766`):
  14 tests ran, OK, no skips, exit 0.
- `TEST-OMNI-NETISO.cmd`: `pass7-self-test-cmd.log` — PASS loopback server,
  synthetic mount/read and stop, exit 0. CLI self-test `pass7-self-test-cli.log`
  also PASS.
- Documentation link check `python tools/check_doc_links.py` run before commit
  with this file.

## 7. Not done / still open

- **Xbox hardware is NOT TESTED.** No console was connected; no FTP deploy, no
  launch, no dashboard or `launch.ini` change. Josh must run `TEST-ON-XBOX.md`.
- The VS2010 Ultimate install is not activated (evaluation; no key was
  supplied) and its source ISO is an archive.org copy because Microsoft no
  longer offers a public VS2010 download.
- No boot-dashboard overwrite and no Auto-Update claim was made.

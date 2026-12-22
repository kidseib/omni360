# Windows pass 6 — Downloads recheck and extracted XDK folder

Branch `windows/plugin-preview` at `c3d27e5`, clean tree. This pass looked again
in `C:\Users\ErrorServer\Downloads` and elsewhere on disk for an already
extracted Xbox 360 XDK, after Josh said one might be there from long ago. One
XDK installer was found, but it came from archive.org and was downloaded during
pass 5, so per the mission's authorized-license rule it was not opened,
installed, extracted or used. Visual Studio 2010 is still not on this machine.
No XEX was built. No source file was changed. No push was attempted. No console
was contacted or changed.

## 1. What was searched

- **Downloads folder** `C:\Users\ErrorServer\Downloads` (confirmed as the real
  Downloads folder from the shell user-folder registry value): full listing
  including hidden files.
- **Recursive name search** for `xtl.h`, `setenv.cmd`, `setenv.bat`,
  `XDKSetup.exe` and `imagexex.exe` in `C:\Users\ErrorServer`, `C:\work`,
  `C:\Program Files`, `C:\Program Files (x86)` and `C:\ProgramData`. The only
  hit was our own PC-test stub `C:\work\omni360\tools\test_7z\shim\xtl.h`, which
  just includes `<windows.h>`.
- **Visual Studio 2010 check:** `C:\Program Files (x86)\Microsoft Visual Studio
  10.0` and `C:\Program Files\Microsoft Visual Studio 10.0` are both absent.
  (Registry, MSBuild and targets state was recorded in `WINDOWS-PASS-5.md` and
  has not changed.)

## 2. What was found in Downloads

`C:\Users\ErrorServer\Downloads` now holds:

- `XBOX360 SDK 21256.3.zip` — 1,521,226,848 bytes, created 2026-12-22 08:38:30,
  last written 08:58:11. Its `Zone.Identifier` stream says:
  - `ReferrerUrl=https://archive.org/details/xbox-360-sdk-21256.3_202204`
  - `HostUrl=https://dn721907.ca.archive.org/0/items/xbox-360-sdk-21256.3_202204/XBOX360%20SDK%2021256.3.zip`
  - `ZoneId=3`
- `XBOX360 SDK 21256.3\` — created 2026-12-22 09:00:15, extracted from that zip.
  It contains **one file only**, no folders:
  - `XBOX360 SDK 21256.3.exe` — 1,526,672,200 bytes, SHA256
    `EFEC946C7B4436D53A6C41BB6BCFF8373387EC97557E92F0EF672C85EADC4BC7`.

### What the installer is

- File version info: ProductName `Microsoft(R) Xbox(R) 360`, FileVersion and
  ProductVersion `2.0.21256.3`, FileDescription `Unpacker, self-extracting
  setup UI`, OriginalFilename `unpacker.exe`, CompanyName `Microsoft
  Corporation`.
- Authenticode signature: **Valid**, signer `CN=Microsoft Corporation, OU=MOPR,
  O=Microsoft Corporation`, issued by Microsoft Code Signing PCA
  (2013-01-24 to 2014-04-24).
- So the file is the real Xbox 360 XDK 2.0.21256.3 self-extracting installer
  as a single EXE. It is **not** an extracted SDK tree: there is no `xdk`
  folder, no `xtl.h`, no `setenv.cmd`, no `.targets`/`.props` files, no
  `imagexex.exe` and no `xboxkrnl.lib` on disk in that folder. I did not run
  or unpack the EXE, so I cannot confirm from here whether its payload includes
  the VS2010-integrated build tools (`Microsoft Xbox 360` build targets,
  `setenv.cmd`); the version 21256.3 normally is the XDK generation that
  installs into Visual Studio 2010, but that is not verified on this machine.

## 3. Why it was not used

- The mission requires an **authorized** Xbox 360 XDK installation/license and
  says: "Do not source leaked SDK archives or distribute the XDK or Xbox SDK
  libraries."
- Pass 5 established that the zip in Downloads came from archive.org (Firefox
  `downloads.json` and now the `Zone.Identifier` stream above), was downloaded
  during pass 5 at 08:38 today, and was extracted at 09:00 today. It is not an
  old local extraction from Josh's own authorized media.
- Archive.org is a file-sharing/repack source, not an official Microsoft
  channel. Per the pass rule, an archive.org XDK was not opened, extracted,
  installed or used. I did not run `XBOX360 SDK 21256.3.exe`.

## 4. What is present and what is missing

Present:

- Microsoft-signed Xbox 360 XDK 2.0.21256.3 self-extracting installer EXE
  (provenance: archive.org download from today, unauthorized for this build).
- MSBuild 4.0 (`C:\Windows\Microsoft.NET\Framework64\v4.0.30319\MSBuild.exe`)
  and git/Python as before.

Missing:

- An **authorized** Xbox 360 XDK installation (with its VS2010 integration and
  build targets/XEX tools). The only copy here is the archive.org download,
  which the rules forbid using.
- **Visual Studio 2010 with Visual C++**: not installed anywhere on this
  machine; the old official Express link is 404 (pass 5).

## 5. Next step

Josh should supply the XDK from his own authorized Microsoft developer media
(or confirm in writing that his own licensed media is the source) and install
Visual Studio 2010 with Visual C++ and the XDK into VS2010 on this machine.
Then run
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1` at
`c3d27e5`. Do not install the archive.org copy.

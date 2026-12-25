# Windows pass 6 — Downloads recheck and extracted XDK folder

Branch `windows/plugin-preview` at `c3d27e5`, clean tree. This pass looked
again in Downloads and elsewhere on disk for an already extracted Xbox 360
XDK, after Josh said one might be there from long ago. One self-extracting XDK
2.0.21256.3 installer was found, but its source was not an authorized
Microsoft channel, so per the mission's authorized-license rule it was not
opened, installed, extracted or used. Visual Studio 2010 was still not on the
build laptop. No XEX was built. No source file was changed. No push was
attempted. No console was contacted or changed.

## 1. What was searched

- Recursive name search for `xtl.h`, `setenv.cmd`, `setenv.bat`,
  `XDKSetup.exe` and `imagexex.exe` in user folders, build folders, Program
  Files and ProgramData. The only hit was the PC-test stub
  `tools/test_7z/shim/xtl.h`, which just includes `<windows.h>`.
- Visual Studio 2010 check: no Visual Studio 10.0 folder or VC compiler was
  present.

## 2. What was found

- `XBOX360 SDK 21256.3.exe` — 1,526,672,200 bytes, SHA256
  `EFEC946C7B4436D53A6C41BB6BCFF8373387EC97557E92F0EF672C85EADC4BC7`.
  File version 2.0.21256.3, Authenticode signature Valid (Microsoft
  Corporation). It is a self-extracting installer, not an extracted SDK tree:
  no `xtl.h`, `setenv.cmd`, `.targets`/`.props` files, `imagexex.exe` or
  `xboxkrnl.lib` was present in the folder.
- The file's provenance was a non-Microsoft download source, not Josh's own
  authorized media. The pass rule forbids using an unauthorized XDK copy, so
  it was not run or unpacked.

## 3. Why it was not used

- The mission requires an **authorized** Xbox 360 XDK installation/license and
  says: "Do not source leaked SDK archives or distribute the XDK or Xbox SDK
  libraries."
- Pass 5 established that the download came from a third-party archive, not an
  official Microsoft channel.
- In pass 7 Josh confirmed in plain words that the XDK 2.0.21256.3 installer
  is his own licensed copy; the pass 7 build used it on that confirmation. See
  `WINDOWS-PASS-7.md`.

## 4. What is present and what is missing

Present:

- Microsoft-signed Xbox 360 XDK 2.0.21256.3 self-extracting installer EXE
  (provenance: third-party download; not used in pass 6).
- MSBuild 4.0 and git/Python.

Missing:

- An **authorized** Xbox 360 XDK installation (with its VS2010 integration and
  build targets/XEX tools).
- **Visual Studio 2010 with Visual C++**: not installed on the build laptop.

## 5. Next step

Supply the XDK from authorized Microsoft developer media (done in pass 7),
install Visual Studio 2010 with Visual C++ and the XDK into VS2010, then run
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1`.

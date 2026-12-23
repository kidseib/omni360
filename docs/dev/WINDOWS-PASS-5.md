# Windows pass 5 — toolchain search and official download check

Branch `windows/plugin-preview` at `5de9ded`, clean tree. This pass looked for
Visual Studio 2010 and the Xbox 360 XDK on the build laptop and through
official Microsoft links. No XDK was found and no official download worked.
Per the pass rule, Visual Studio 2010 was not installed on its own and the
build stopped. No XEX was built. No push was attempted. No console was
contacted or changed. No source file was changed.

## 1. What was searched

- Fixed drives, mounted images, user folders, Program Files, ProgramData and
  temporary folders on the build laptop were checked by name for VS2010 and
  Xbox 360 SDK installers, installed tools (`imagexex.exe`, `xboxkrnl.lib`,
  `xtl.h`) and installer images. None was found.
- Registry and installed state: no `VisualStudio\10.0` or `Xbox 360 SDK`
  entries, no `Microsoft.Cpp\v4.0` targets folder and no `cl.exe`. MSBuild 4.0
  was present, but the Visual C++ targets were not. Environment `XEDK`,
  `VCTargetsPath` and `VSINSTALLDIR` were empty.

## 2. What Microsoft's official pages said

- Visual Studio 2010 is out of support. The old Express download link returns
  HTTP 404; the installer needs an authorized Visual Studio subscription or
  media.
- Xbox 360 XDK resources are for licensed or managed partners only and are not
  publicly available from Microsoft.

## 3. Stopping point and missing component

Per the pass rule, Visual Studio 2010 was not installed on its own. Nothing was
built, so no build errors were produced and no source fix was needed.

**One missing component: the authorized Xbox 360 XDK installer (with its
Visual Studio 2010 integration).** Visual Studio 2010 with Visual C++ was also
missing.

## 4. Next step

An authorized Xbox developer machine must supply the Xbox 360 XDK media and
VS2010 with Visual C++ (done in pass 7 on Josh's confirmation), then run
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1`.

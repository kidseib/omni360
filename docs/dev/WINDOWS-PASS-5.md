# Windows pass 5 — toolchain search and official download check

Branch `windows/plugin-preview` at `5de9ded`, clean tree. This pass looked for
Visual Studio 2010 and the Xbox 360 XDK on this machine and through official
Microsoft links. No XDK was found and no official download worked. Per the pass
rule, Visual Studio 2010 was not installed on its own and the build stopped. No
XEX was built. No push was attempted. No console was contacted or changed. No
source file was changed.

## 1. What was searched

- **Drives:** `C:` is the only fixed drive with files (NTFS, 446.5 GB, 276,665
  files in 46,791 folders). `F:` is an empty DVD drive (0 bytes). `Get-DiskImage`
  showed no mounted ISO, VHD or WIM image. Disk 0 has only these partitions:
  System 100 MB, Reserved 16 MB, `C:`, Recovery 509 MB NTFS with no drive letter
  (not mounted or changed). The WSL file `C:\WSL\Ubuntu\ext4.vhdx` was checked by
  name.
- **Folders checked directly:** `C:\Users\ErrorServer` (Desktop, Downloads,
  Documents), `C:\Users\Public`, `C:\work` (installers, tools, release, review,
  desktop-archive), `C:\Program Files`, `C:\Program Files (x86)`,
  `C:\ProgramData`, `C:\tmp`, `C:\c`, `C:\Recovery`.
- **Full name scan of `C:\`:** 276,665 files and 46,791 folders checked by name
  against these patterns: `*xdk*`, `*xedk*`, `xbox 360 sdk`, `xbox360sdk`, `*xdksetup*`,
  `imagexex.exe`, `xboxkrnl.lib`, `*vs2010*`, `*en_vs_2010*`, `visual c++ 2010`,
  `visual studio 2010`, `vc_stdx`, `vc_express`, `wdexpress`, `vcsdk`, `enu_vs`,
  `xbox360`, `xbox_360`. It also listed `*.iso`, `*.img`, `*.vhd`, `*.vhdx` and
  `*.wim` files larger than 10 MB. The scan skipped `WinSxS`, `servicing`,
  `CbsTemp`, Recycle Bin, System Volume Information and junction points.
  Log: `C:\work\omni360-build\pass5-fastsearch.txt`.
- **Registry and installed state:** `VisualStudio\10.0` (HKLM 32/64 and HKCU),
  `Xbox 360 SDK` (HKLM 32/64 and HKCU) and Windows SDK v7.0A keys are absent.
  MSBuild 4.0 exists (`C:\Windows\Microsoft.NET\Framework64\v4.0.30319\MSBuild.exe`)
  but the Visual C++ targets folder
  `C:\Program Files (x86)\MSBuild\Microsoft.Cpp\v4.0` is absent.
  `C:\Program Files (x86)\Microsoft Visual Studio 10.0`,
  `C:\Program Files (x86)\Microsoft Xbox 360 SDK` and `VC\bin\cl.exe` are absent.
  Uninstall entries have no Visual Studio 2010 or XDK (only Visual C++ 2022
  runtimes and VS Code). Environment `XEDK`, `VCTargetsPath` and `VSINSTALLDIR`
  are empty. Log: `C:\work\omni360-build\pass5-reg.txt`.

## 2. What was found

- **No Visual Studio 2010 installer or ISO, no `en_vs_2010` media, and no
  `Microsoft.Cpp.Default.props` targets** on `C:`.
- **No Xbox 360 XDK installer or install:** no `XDKSetup.exe`, `imagexex.exe`,
  `xboxkrnl.lib`, `Microsoft Xbox 360 SDK` folder or XDK registry entry. The only
  ISO/IMG files on the drive are Windows Defender WIM files and the WSL
  `ext4.vhdx`; none is an installer.
- **Two archive files in `C:\Users\ErrorServer\Downloads` were created at
  08:38 during this pass by Firefox (not by this agent):**
  - `XBOX360 SDK 21256.3.zip` — 0 bytes.
  - `XBOX360 SDK 21256.H7P8_c-9.3.zip.part` — 193,363,719 bytes at the scan,
    287,440,647 bytes at 08:41:40 and still growing.
  Firefox `downloads.json` gives the source as
  `https://dn721907.ca.archive.org/0/items/xbox-360-sdk-21256.3_202204/XBOX360%20SDK%2021256.3.zip`
  (1,521,226,848 bytes total). This is an archive.org repack, not Microsoft
  media, so per the rules it was **not** opened, extracted, installed or used.
  The download was left alone and was not started or stopped by this agent.
- Other name matches were only our own files (`XDK-READY.md`, patch names with
  "VS2010"), one Gradle Java source file with "provider" in its name, and the
  WIM/WSL images above. None is usable as a toolchain.

## 3. What Microsoft's official pages said

- **VS2010 Express all-in-one link:** `https://go.microsoft.com/?linkid=9709969`
  returns 302 to `http://go.microsoft.com/fwlink/?LinkID=188843&clcid=0x409`,
  then 302 to
  `https://download.microsoft.com/download/1/E/5/1E5F1C0A-0D5B-426A-A603-1798B951DDAE/VS2010Express1.iso`,
  which returns **HTTP 404** (a 1,213-byte HTML error page). No ISO was
  downloaded, so there was no file to signature-check.
- **Microsoft Learn:** Visual Studio 2010 is out of support. A Microsoft Q&A
  answer (Aug 2024) says there is no public download; another Microsoft answer
  says a Visual Studio Subscription is needed for the ISO. The old Microsoft
  forum answer that gives linkid 9709969 now leads to the 404 above.
- **Xbox 360 XDK:** Microsoft's official developer pages
  (`developer.microsoft.com/en-us/games/resources`,
  `learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/development-downloads/access-resources`
  and Microsoft Q&A) say Xbox SDK/XDK resources are for licensed or managed
  partners only and are not publicly available. The developer resources page
  lists only the "Microsoft XBOX One Development Kit (XDK)" private archive
  (`aka.ms/xdkdl`, redirects to a Microsoft software-download page that timed
  out here). No official Microsoft download for the Xbox 360 XDK was found.
  This machine has no Visual Studio installation or Visual Studio subscription
  sign-in (`IdentityService` and `VSCommon` folders are absent).

## 4. Stopping point and missing component

Per the pass rule, Visual Studio 2010 was not installed on its own. Nothing was
built, so no build errors were produced and no source fix was needed.

**One missing component: the authorized Xbox 360 XDK installer (with its
Visual Studio 2010 integration).** It is not on this machine and Microsoft has
no public download for it. Visual Studio 2010 with Visual C++ is also missing
and its old official link is 404, so it would need an authorized source as
well.

## 5. Next step

Josh or an authorized Xbox developer machine must supply the authorized Xbox 360
XDK media and VS2010 with Visual C++, then run
`powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1` at
`5de9ded`. Do not use the archive.org download in Downloads.

# Omni360 plugin preview — Windows agent mission

> Status (2026-12-24): passes 1-7 are done. Pass 7 built `Omni360.xex` from `14b2b53`; on 2026-12-24 it started on Josh's Xbox 360 and Settings > Plugins showed the "Network games (NetISO)" toggle, which can be switched on and off. The rest of the hardware test list is NOT TESTED. Fork `master` has upstream 0.43.0-beta plus the plugin work (`CURRENT_VERSION` `0.43.0-plugin-preview.2`). Josh built `Omni360.xex` from `master` `6e7770e` on 2026-12-24 (SHA256 `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`) and published it as prerelease `v0.43.0-plugin-preview.2`; that build is NOT TESTED on Xbox yet. See `WINDOWS-PASS-7.md` and `UPSTREAM-SYNC.md`. The original mission text below is kept as history.

## Target and scope
Owner: Josh / kidseib. Work in the fork only: https://github.com/kidseib/omni360, branch experimental/plugin-sdk. Preserve upstream AGPL-3.0 notices and separate upstream GPL-3.0 NetISO Manager attribution. Do not push to master, overwrite upstream, alter other projects, or publish a release without Josh's approval. Create a separate working branch, e.g. windows/plugin-preview, then push and open a PR into experimental/plugin-sdk.

**The Windows agent has no Xbox.** Josh will manually test the build on his own modified Xbox 360 (previously BadAvatar/XeUnshackle). Do not attempt FTP deploy, Xbox live connection, automatic launch, or hardware tests; don't mark any hardware test passed. Give Josh an actual installable XEX and an easy test checklist. Do not set it as the boot dashboard.

## What is already done
- Header-only C++98 source-level SDK v1: descriptors, claims/launch provider, diagnostics callback, enable policy, compile-time registry.
- Settings > Plugins source integration: both built-ins default disabled, settings.txt persists switches, SDK diagnostics button, provider launch block message. Preview text is English only.
- NetISO provider recognizes existing launcher folders directly under Hdd1:\NetISO; disabled/missing/invalid tile blocks library launch. Normal local games use existing launch path.
- Separate PC bridge in plugins/netiso/pc; Python GUI and CLI; chooses a folder of owned ISO/extracted backups, downloads pinned NetISO Manager dependencies with hash verification, syncs launcher tiles via FTP and serves the selected Xbox IP on the LAN. A separately established compatible NetISO system driver is required. **Not a native SMB driver** and not proof of BadAvatar compatibility.
- Verified desktop C++98 provider and SDK host tests with ASan/UBSan; 10 Python tests including synthetic real localhost protocol mount/read. Neither Xbox XEX nor Windows GUI has been compiled/run here. Native source integration is unverified.

## Build tools
1. Git for Windows, Python 3.10+ with Tkinter, Visual Studio 2010 with VC++ and official Xbox 360 XDK integrated into VS2010 (authorized installation/license required). The repo documents this in COMPILING.md. Do not source leaked SDK archives or distribute the XDK or Xbox SDK libraries. If missing, report the precise missing component and ask Josh; do not invent a binary. Use Windows/VM if necessary.
2. Clone and create a branch:
   ```powershell
   git clone --branch experimental/plugin-sdk https://github.com/kidseib/omni360.git
   cd omni360
   git switch -c windows/plugin-preview
   git status --short
   git rev-parse HEAD
   ```
3. Read CLAUDE.md, COMPILING.md, docs/dev/PLUGIN-SDK-HANDOFF.md and plugins/netiso/pc/README.md first. Confirm Omni360.sln opens in VS2010 and Release | Xbox 360 is selected. Baseline clean build first in a separate worktree from origin/master. Do not modernize toolset without a reason; don't mix binaries from the original build into the candidate.
4. Run the supplied tools/build_plugin_preview.ps1 in Windows PowerShell 5.1 (or newer) with a clean isolated checkout and your installed MSBuild 4.0. It calls solution Rebuild in Release | Xbox 360, turns off post-build deployment, verifies new XEX2 magic, and stages a candidate plus SHA256 and build log. If XDK toolchain projects need custom setup, fix and document it, rerun until MSBuild exits 0. If IDE required, select Build Solution (AtgFramework and Omni360Guide before XboxTLS); disable post-build events first. Do not accept a stale binary or fabricate an XEX. No remote console needed to compile.
5. Run both C++ host tests with a desktop C++98 toolchain (MSVC or g++); for g++:
   ```sh
   g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/launch_provider_test.cpp -o launch_provider_test
   g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/plugin_host_test.cpp -o plugin_host_test
   ```
   Run both executables. From plugins/netiso/pc run python -m unittest -v test_bridge. Set NETISO_TEST_SOURCE to the verified pinned upstream app source directory to enable the actual protocol test (do not claim it passed if skipped). See OmniNetISO.py constants. Run START-OMNI-NETISO.cmd on Windows; verify folder chooser, private-IP validation, clear errors, no credentials persisted. No Xbox necessary; use synthetic tests and localhost/FTP mock. Do not scan Josh's folders or launch games.

## Review native code and fix compilation
- Check src/main.cpp SettingsPage mapping, sidebar layout/navigation and focus when toggling; ensure ApplyPluginSettings runs after settings defaults; verify both on/off states and SettingsOutcome rebuild. Test code builds with actual XDK headers and C++98 compiler. The diagnostics button should run only enabled; result message visible and logged.
- Check Launch.cpp / Launch.h, PluginRegistry.h and SDK; ordinary games unaffected, managed tiles bypass trainer selection; disabled tiles cannot silently fall through. NetISO driver installation is **not** part of this app. Do not change launch.ini or automatically load third-party modules.
- Inspect what happens when launcher is missing config, PC offline, unsupported softmod. Until hardware verification, clearly label network experimental, no promises of compatibility. Direct file browser launch is outside the provider's library guard.
- Preserve fork-only update URL; unsigned preview distributed manually, do not reuse upstream signing keys or claim compatible auto-update.
- The SDK is compile-time, not a dynamic XEX ABI, plugin marketplace, or untrusted code sandbox. Add a minimal SDK example/readme if helpful. Dynamic loading, network provider scan identity, tile deletion/duplicate management and online/offline UI are future work after this candidate.

## Deliverable to Josh (not a screenshot or source archive alone)
- One ZIP with a brand-new, built Release/Omni360.xex (rename to default.xex only if necessary for an install-folder convention; keep original filename preferred), required runtime assets according to upstream setup guide, exact Git commit, SHA256 and build log. Include a separately identified PC bridge folder (scripts and README, not proprietary third-party driver). Include TEST-ON-XBOX.md and a short change log. Do not include credentials, keys, XDK files, copyrighted games or private configuration.
- A successful build is **an installable candidate for hardware testing**, NOT verified working on Xbox. Check XEX2 magic and use XDK inspection tool if available; record size, timestamp, title ID and hash. The original dashboard must remain intact.
- Push your source branch to the fork and submit a PR targeting experimental/plugin-sdk. Attach the build ZIP privately to Josh or use an approved release mechanism; no public release until Josh authorizes. Share PR link, full commit SHA, file hash, build log, host test logs and any blockers. Ask Josh to run the hardware checklist.
- If no authorized XDK is available, deliver code/test fixes plus exact blocker; do not send a fake XEX or repack an upstream XEX.

## Acceptance
A clean Windows compile; XEX2 candidate produced from the PR commit; both host executables and 10 Python tests pass without skipped integration; Windows GUI smoke test; readable test checklist. Only Josh can confirm on-console startup, tab, toggles, diagnostics, title launch, and actual network play. Record each as PASS/FAIL/NOT TESTED with device/softmod, logs and observed behavior. Network success requires gameplay with live reads from the PC drive, not just a tile or a launch screen.

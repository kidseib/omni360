# Review pack — Omni360 Windows pass 4

Branch `windows/plugin-preview`: pass 4 commit on top of `25e65ca`, based on
`experimental/plugin-sdk` at `54368d2`. Nothing was pushed and no XEX was built
(no VS2010/XDK on this laptop). No console was contacted or changed. No new
features were added in pass 4; it adds this pack, fixes four defects and proves
the bundle/patches reproduce the branch.

## 1. What the branch changes against `experimental/plugin-sdk`

### Plugin SDK and host

- `plugins/sdk/LaunchProvider.h` — SDK v2 (`LaunchProviderVersion = 2`), explicit
  `NetworkIdentity` (`NetworkNone`, `NetworkNetIso`), `Services.networkReachable`,
  `LaunchPlan.networkIdentity` / `offline`, `LaunchProvider.networkIdentity`,
  stricter provider validation. Reason: a plugin must say it is a network
  provider instead of being guessed from its name.
- `plugins/sdk/PluginHost.h` — v2 descriptor validation (`networkIdentity`,
  `networkName`), shared `PluginSdkVersion = 2`, network identity helpers
  (`IsNetworkPlugin`, `NetworkIdentityForFolder`, `NetworkManagedFolder`),
  offline block before any file read or provider prepare, disabled-plugin policy,
  and `PreferLocalNetworkCopy`. Pass 4 makes a zero media ID or disc number
  "unknown" so a same-title local copy still beats a network tile; known
  different releases stay separate.
- `plugins/PluginRegistry.h` — registry adds the example plugin and identity/name
  fields on all descriptors; `LoadPluginSettings` / `SavePluginEnabled` share the
  console's `settings.txt` read/write rules. Pass 4 skips invalid descriptors
  before reading settings.
- `plugins/diagnostics/DiagnosticsPlugin.h` — one missing path-safety check
  added (`Hdd1:\Games\..\Example`); PASS text already claimed it.
- `plugins/example/ExamplePlugin.h`, `plugins/example/README.md` — minimal
  sample: default off, claims only `Hdd1:\ExamplePlugin\Demo`, always blocks,
  does no file or network I/O and launches nothing.
- `plugins/tests/launch_provider_test.cpp`, `plugins/tests/plugin_host_test.cpp`
  — host tests for v2, offline, persistence, local-copy rule and example safety.
  Pass 4 adds malformed/truncated/missing settings cases, unknown-key
  preservation in the fake settings file, zero-ID collisions and example no-I/O.

### Settings > Plugins

- `src/main.cpp` — Plugins page (pass 1), `ApplyPluginSettings` and
  `ToggleBuiltInPlugin` now use the SDK load/save helpers so the switch in
  `settings.txt` is the only source of truth and survives a relaunch; diagnostic
  log writes the full message. Reads optional `netiso-pc: <private IPv4>`.
  Pass 4 adds `SettingsGetsWholeLine` for rewrites: `SetSettingsValue` and
  `WriteSettingsLines` keep every other line byte for byte (comments, unknown
  keys, malformed text, long lines, NUL bytes, missing final newline) and no
  longer split lines at 512 bytes. Missing or malformed plugin values read as
  disabled (safe default).

### Launch guard

- `src/Launch.cpp/.h` — plugin state, `ResolveBuiltInLaunch` preflight through
  the SDK, `PluginLaunchBlockReasonForPath`, `ConfigureLaunchPlugins`,
  `IsPluginManagedGame`, `IsPluginNetworkGame`, `IsPluginNetworkFolder`.
- `src/main.cpp` — library launch, Files A-launch and apps shelf (`PlayApp`) call
  the same preflight, so a managed tile cannot bypass a disabled or blocked
  plugin. Local unmanaged games keep the normal launch path. Pass 2 fixed the
  `ParentFolderOfFile` length guard so short managed paths cannot skip it.

### NetISO provider

- `plugins/netiso/NetIsoLaunchProvider.h` — provider now declares
  `NetworkNetIso`. Existing behaviour unchanged: claims `Hdd1:\NetISO` and its
  direct child tiles only, blocks the root, nested/invalid paths and tiles
  missing `netiso.cfg`; it does not install, mount or edit anything. The tile's
  own launcher handles the mount.

### Offline probe

- `src/Launch.cpp/.h` — pass 4 replaces the synchronous probe (which could wait
  250 ms on the UI/launch path) with a worker thread every 3 s and cached answer.
  `NetworkReachableProbe` only reads the cached atomic value; it never blocks.
  Bad address reads offline; socket-not-ready keeps the previous/unknown answer
  (online) so startup before `StartNetwork()` does not show false offline.
- `src/main.cpp` — `netiso-pc:` setting configures the probe; `ReadLibrary`
  appends `(NetISO offline)` to offline network tile names; launch uses the
  provider's offline block with a plain message.

### Storage / deletion accounting

- `src/main.cpp` — `FillStorageRequest` skips network folder games
  (`IsPluginNetworkGame`) and pass 4 also skips network library roots
  (`IsPluginNetworkFolder`) even if one is set as a games folder. `MergeNewGames`
  uses `PreferLocalNetworkCopy`, with pass 4's no-media-ID collision fix.
- `src/StorageScan.cpp` — unchanged. Storage totals and `RemoveTitleContent`
  use only the folders and roots in that request, so network tiles are neither
  counted nor listed for removal, while a local copy of the same title is still
  counted and can still be removed.

### PC bridge

- `plugins/netiso/pc/OmniNetISO.py` — 0.3.0-preview GUI/CLI bridge. Pass 1/2
  validation (folder exists, private IPv4), one-window layout, plain errors,
  no password saved; pass 3 adds `self_test()` and `--self-test` loopback
  mount/read with a synthetic temporary disc and `TEST-OMNI-NETISO.cmd`.
  Downloads pinned NetISO Manager files on first use and checks each git-blob
  hash; serves only the chosen Xbox on the LAN; sends tiles over FTP without
  overwriting other folders. Does not install drivers, edit `launch.ini`, touch
  Aurora or open firewall ports.
- `plugins/netiso/pc/START-OMNI-NETISO.cmd`, `TEST-OMNI-NETISO.cmd`,
  `test_bridge.py`, `README.md` — launchers, 14 desktop tests, setup/limits docs.
- `tools/build_plugin_preview.ps1` — detects Framework MSBuild, VS2010, VC
  targets and the authorized XDK platform; prints one `ERROR:` line if missing;
  requires clean tree; rebuilds Release | Xbox 360 without deploy; checks fresh
  `Omni360.xex`, XEX2 magic, Title ID `0xFFFF0360`; records SHA256/BUILD-INFO;
  stages PC-Bridge including both CMD files. No console connection.
- `Common/AtgFramework2010.vcxproj`, `GuidePlugin/Omni360Guide.vcxproj`,
  `XboxTLS2.vcxproj` — `VCTargetsPathFallback` property group before the VC
  props import; fixes the unresolved `C:\Microsoft.Cpp.Default.props` error.

### Docs

- `README.md`, `docs/Setup Guide.md` — SDK v2, self-test, BadAvatar limits.
- `plugins/sdk/README.md`, `plugins/netiso/pc/README.md`,
  `plugins/example/README.md` — API, bridge, example guides.
- `docs/dev/TEST-ON-XBOX.md`, `XDK-READY.md`, `BADAVATAR-NETISO.md` — manual
  checklist, XDK build steps, public facts/unknowns/safe order/stop signs for
  BadAvatar and XeUnshackle.
- `docs/dev/PLUGIN-SDK-HANDOFF.md`, `WINDOWS-PASS-1.md` to `WINDOWS-PASS-4.md`
  — handoffs and test evidence; this `REVIEW-PACK.md`.

## 2. Risks a reviewer should look at first

1. **`src/Launch.cpp` and `src/main.cpp` are not compiled here.** No VS2010/XDK.
   Read them for C++98/MSVC issues and XDK API differences. This is the top risk.
2. **Probe worker** (`src/Launch.cpp`): Xbox thread and socket behaviour, lock
   safety, thread start before `StartNetwork()`, and whether 3 s is acceptable
   lag when the PC goes offline/online. It currently reports unknown as online.
3. **Local-over-network merge** (`PreferLocalNetworkCopy`, `MergeNewGames`):
   zero media ID/disc number is a wildcard. Confirm this cannot hide a different
   game that shares a title ID (for example GTA IV and Episodes) when one side
   has missing metadata.
4. **Settings rewrite** (`SettingsGetsWholeLine`, `SetSettingsValue`,
   `WriteSettingsLines`): verify long, malformed or binary `settings.txt` files
   keep unknown lines exactly on console; host tests use a fake file, not the
   real `main.cpp` parser.
5. **Storage request** (`FillStorageRequest`): confirm skipping network roots and
   folder tiles does not hide local content when a title has both a local copy
   and a NetISO tile, and that removal still deletes only the local copy.
6. **PC bridge trust**: pinned GitHub revision plus hash checks; first use needs
   Internet. Verify no password is saved and the server binds only to the chosen
   private address. No driver or NAND change is made.
7. **Example plugin**: intended to do nothing harmful when enabled by mistake;
   confirm in review that it only matches its sample path and always blocks.

## 3. Exact test evidence

Commands run from the repo root unless noted. Logs are in the pass 4 ZIP under
`test-logs/`.

```text
# C++98 host tests (w64devkit 2.12.1, GCC 16.2.0), pass 4
g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/launch_provider_test.cpp -o launch_provider_test && ./launch_provider_test
  PASS  "Launch provider tests passed"
g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/plugin_host_test.cpp -o plugin_host_test && ./plugin_host_test
  PASS  "Plugin host and diagnostic tests passed"
  (covers network identity, offline block, relaunch persistence, malformed/truncated/missing
   settings values, unknown-key preservation in fake file, zero-ID local-vs-network collision,
   example plugin no file/probe/executable path)

# ASan/UBSan host builds: SKIPPED (MinGW w64devkit has no libasan/libubsan)

# PC bridge, pass 4
cd plugins/netiso/pc
python -m py_compile OmniNetISO.py test_bridge.py                                  PASS
python -m unittest -v test_bridge                                                PASS (12 passed, 2 integration skipped; no source folder)
TEST-OMNI-NETISO.cmd with fresh temporary LOCALAPPDATA (real pinned download)     PASS (exit 0, PASS: loopback server started, accepted a synthetic client, mounted and read the disc, then stopped. No Xbox was used.)

# PC bridge, pass 3 (Python unchanged in pass 4)
NETISO_TEST_SOURCE=<pinned app folder> python -m unittest -v test_bridge         PASS (14/14, hashes re-verified)
python OmniNetISO.py --self-test --netiso-source <pinned app folder>             PASS (exit 0)

# Handoff proof, pass 4
# Fresh clone of experimental/plugin-sdk at 54368d2, then six pass 1-3 patches:
git clone --single-branch --branch experimental/plugin-sdk file:///C:/work/omni360 patch-clone
git am patches/0001-*.patch ... patches/0006-*.patch
  base HEAD 54368d2, base tree ec626f6fa949ef431257e75d77dc927f701509b4
  patched tree efcb9cf409cf0afe7f69e1b9cde02deccf01c4e6 = 25e65ca tree  (PATCH_TREE_MATCH=YES)
# Fresh clone at 54368d2, then fetch bundle windows/plugin-preview:
git bundle verify windows-plugin-preview.bundle
git fetch windows-plugin-preview.bundle windows/plugin-preview:windows/plugin-preview
git checkout windows/plugin-preview
  restored commit 25e65ca90aca87be687f693691b040f10ee0063c
  restored tree efcb9cf409cf0afe7f69e1b9cde02deccf01c4e6  (BUNDLE_TREE_MATCH=YES, BUNDLE_COMMIT_MATCH=YES)

# Other checks
python tools/check_doc_links.py                                                   PASS (all Markdown links resolve)
tools/build_plugin_preview.ps1 on this laptop                                    PASS detection: one clear ERROR line for missing VS2010/XDK
Real VS2010 + XDK build / XEX2 magic / Title ID / SHA256                          SKIPPED/FAIL (blocked: no VS2010/XDK)
Hardware run                                                                      SKIPPED (no console)
```

The refreshed ZIP has the pass 4 bundle and patch series on top of the same base;
its restore check is in `test-logs/pass4-handoff-verify-refreshed.log`.

## 4. Questions only hardware can answer

1. Does the branch build cleanly with the authorized VS2010 + XDK, produce
   `Release\Omni360.xex` with XEX2 magic and Title ID `0xFFFF0360`, and what are
   its bytes/SHA256?
2. On the console, do Settings > Plugins toggles save to `settings.txt`, survive
   a restart, and keep a disabled NetISO tile blocked from the library, Files
   A-launch and apps shelf? Does the SDK diagnostic PASS?
3. Does the async probe keep the UI smooth with a bad, silent or slow
   `netiso-pc:` address? Does `(NetISO offline)` appear and clear within a few
   seconds after the PC starts/stops? Does launch block with the plain message
   and no crash or launch attempt?
4. When a local copy and a NetISO tile share a title ID, does the local copy win
   in both scan orders; does Storage exclude the tile from totals/removal while
   still counting and removing the local copy (and leaving the tile alone)?
5. Does NetISO actually work on Josh's console setup (RGH/JTAG first; BadAvatar,
   ABadAvatar and XeUnshackle are unverified)? Does a stamped tile mount, read
   from the PC through play, return through Guide, and allow a local game to
   launch afterwards?
6. Does the PC bridge sync tiles over real Xbox FTP and serve a real console on
   the LAN (firewall prompt, password handling, port 4323)? Does
   `TEST-OMNI-NETISO.cmd` PASS on Josh's PC?
7. If the example plugin is enabled by mistake, does it only block its sample
   folder and change nothing else?

## 5. Licensing state

- Omni360 stays **AGPL-3.0**: `LICENSE` is intact, the copyright/credits section
  of `README.md` is unchanged, and existing files keep their headers. New plugin
  source and test files carry `SPDX-License-Identifier: AGPL-3.0-only`.
- **NetISO Manager (GPL-3.0)** is independent third-party software, not
  relicensed. Attribution and notice live in the header of
  `plugins/netiso/pc/OmniNetISO.py` ("Uses the independently distributed
  GPL-3.0 NetISO Manager modules and launcher"), in
  `plugins/netiso/pc/README.md` (project link, driver requirement, GPL-3.0
  notice) and in `docs/dev/BADAVATAR-NETISO.md` / root `README.md`. Its pinned
  upstream files are downloaded on first use after git-blob hash checks and are
  **not** stored in this repo or ZIP; they remain under GPL-3.0 and its notices.
- **No new third-party binaries** are bundled: the branch adds C++98 headers,
  source edits, Python text files, CMD launchers, docs, patch text and a git
  bundle of repo source. No XDK files, no XEX, no NetISO driver/launcher binary,
  no game files and no credentials are included. The PC self-test's synthetic
  `stub.xex` is generated in a temporary folder and deleted. Existing vendored
  libraries in the base repository keep their own licences (see README).

## 6. Next actions and the two blockers

The two external blockers are unchanged:

1. **No authorized Visual Studio 2010 + Xbox 360 XDK** on this laptop. Josh or
   another authorized machine must build and test the XEX.
2. **`ErrorSeib` is pull-only on `kidseib/omni360`.** A write-enabled account
   (or write access) is needed to push and open the PR. Never push to `master`.

Next actions, in order:

1. ChatGPT reviews this pack; report any source defect before the build.
2. Josh (or a write-enabled account) fetches the pass 4 bundle and runs the two
   commands in `PUSH-COMMANDS.txt` to push `windows/plugin-preview` and open the
   PR against `experimental/plugin-sdk`.
3. On a PC with authorized VS2010 C++ and XDK, run
   `powershell -ExecutionPolicy Bypass -File tools\build_plugin_preview.ps1`;
   record XEX bytes, SHA256 and Title ID.
4. Run `TEST-OMNI-NETISO.cmd` on that PC, then on the console follow
   `TEST-ON-XBOX.md` and `BADAVATAR-NETISO.md`. Do not install drivers or edit
   `launch.ini` as part of this work.

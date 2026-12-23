# Windows pass 3 — SDK v2 pieces, example plugin, PC self-test, push bundle

Branch `windows/plugin-preview`, base pass 2 commit `b1ec9a9` (base
`experimental/plugin-sdk` at `54368d2`). No push was attempted. No XEX was
produced: Visual Studio 2010 and the authorized Xbox 360 XDK are not installed
on this laptop. No console was contacted or changed.

## 1. SDK v2 (source-level, C++98)

Files: `plugins/sdk/LaunchProvider.h`, `plugins/sdk/PluginHost.h`,
`plugins/PluginRegistry.h`, `plugins/netiso/NetIsoLaunchProvider.h`,
`src/Launch.cpp/.h`, `src/main.cpp`.

- **Explicit network-provider identity.** `NetworkIdentity` (`NetworkNone`,
  `NetworkNetIso`) is on both `PluginDescriptor` and `LaunchProvider`, with a
  static `networkName` (`"NetISO"`) on the descriptor. Descriptors validate the
  identity/name; a network descriptor must have claims + provider; a
  descriptor/provider identity mismatch blocks with "incompatible
  network-provider identity". `LaunchPlan` carries `networkIdentity` and
  `offline`. Helpers `IsNetworkPlugin`, `NetworkIdentityForFolder` and
  `NetworkManagedFolder` identify network tiles without file reads.
- **Enable/disable across relaunch.** `LoadPluginSettings` and
  `SavePluginEnabled` in `PluginRegistry.h` use the host's existing
  `settings.txt` rules (`yes`/`off`, default off, unique key per plugin).
  `main.cpp`'s `ApplyPluginSettings` and `ToggleBuiltInPlugin` now use them, and
  reload after every toggle. A disabled provider still reserves its folders, is
  never probed, never calls `prepare`, and never falls through to a normal
  launch after relaunch.
- **Offline state.** `Services.networkReachable` is an optional host callback.
  When an enabled network provider is unreachable, `ResolveManagedLaunch`
  returns `BlockLaunch` with `offline = true` and "Network games are offline.
  Start the PC server and check the PC is on the same home network." before any
  tile file check, so no launch is attempted and no crash path is entered.
  `Launch.cpp` supplies the probe: `netiso-pc: <private IPv4>` in the preview's
  `settings.txt` enables a cached non-blocking TCP check to port 4323
  (`ConfigureNetIsoProbe`); with no line, unknown is treated as online and the
  launcher's own PC-not-reachable message applies. `ReadLibrary` appends
  `(NetISO offline)` to offline network tile names; `PlayLibraryGame` shows the
  blocked message from the same provider plan.
- **Network entries excluded from local storage and deletion.** `FillStorageRequest`
  skips network-managed folder games, so they are not counted in local storage
  totals, not listed for removal in Storage, and not deleted by
  `RemoveTitleContent`. `RemoveFolderGame` is unchanged. Local game entries and
  their launch path are not changed.
- **Local copy preferred.** `PreferLocalNetworkCopy` encodes the rule for the
  same release (title ID, media ID, disc number): a local copy replaces a
  network tile found earlier, and a network candidate is dropped when a local
  copy is already listed. `MergeNewGames` uses it; all other duplicate and
  local-local rules are unchanged.

Not compiled here: `src/Launch.cpp`, `src/main.cpp` and the XDK project need
VS2010 + XDK. The SDK/provider logic is compiled and exercised by the host
tests below.

## 2. Example plugin

- `plugins/example/ExamplePlugin.h`: registers via `PluginRegistry.h` as
  `PluginExample` (default off, settings key `plugin-example: `), claims exactly
  `Hdd1:\ExamplePlugin\Demo` (case-insensitive, nested folders not claimed) and
  always returns `BlockLaunch` with a clear message. It reads/writes nothing and
  launches nothing. `CheckExample` passes only when the claim blocks as
  intended.
- `plugins/example/README.md`: three-step add procedure for a third-party
  plugin (copy header, register descriptor, rebuild/test), with the descriptor
  line and host-test commands.
- Compiled into both host tests through `PluginRegistry.h`; `plugin_host_test`
  asserts the descriptor is valid, disabled-by-default blocks, enabled claims
  and blocks with no file reads, a different folder is `NotHandled`, and the
  diagnostic passes only when enabled.

## 3. PC bridge self-test (0.3.0-preview)

- `OmniNetISO.py` gains `self_test(source=None, log=print)` and CLI
  `--self-test`. It creates a temporary synthetic game (XEX2 metadata only,
  never a real executable), prepares the pinned verified modules, starts the
  restricted server on `127.0.0.1`, accepts a synthetic client, checks ping,
  tile name, mount, disc size and a 2048-byte read against the synthetic disc,
  stops the server and prints
  `PASS: loopback server started, accepted a synthetic client, mounted and read the disc, then stopped. No Xbox was used.`
- `TEST-OMNI-NETISO.cmd`: double-click launcher for `--self-test` (same
  `py -3` / `python` detection as `START-OMNI-NETISO.cmd`, pauses at the end).
  One command or one double-click; no Xbox, no firewall change, no files left.
- Build script stages `TEST-OMNI-NETISO.cmd` with the PC bridge.
- No GUI layout change. README updated; `test_bridge.py` gains an integration
  self-test (14 tests total).

## 4. Push bundle and patch series

In the pass 3 ZIP (generated after the pass 3 commit):

- `windows-plugin-preview.bundle`: git bundle of `windows/plugin-preview` with
  base `experimental/plugin-sdk` as prerequisite (all commits from
  `54368d2` through the pass 3 commit).
- `patches/`: the full `git format-patch experimental/plugin-sdk..windows/plugin-preview`
  series.
- `PULL-REQUEST.md`: ready PR title and body for `experimental/plugin-sdk`.
- `PUSH-COMMANDS.txt`: exact commands.

Commands once Josh has write access (from a clone with the bundle if needed):

```sh
git fetch <unzip-folder>/windows-plugin-preview.bundle windows/plugin-preview:windows/plugin-preview
git push -u origin windows/plugin-preview
gh pr create --base experimental/plugin-sdk --head windows/plugin-preview --title "Omni360 Windows pass 3: Plugin SDK v2, example plugin, PC self-test" --body-file PULL-REQUEST.md
```

No push was attempted here (ErrorSeib is pull-only on kidseib/omni360).

## 5. Docs

- `docs/dev/BADAVATAR-NETISO.md`: public facts on NetISO, NetISO Manager, the
  ConsoleMods wiki list, XeUnshackle/Byrom90, BadUpdate/ABadAvatar and the
  DashLaunch NAND warning; what is unverified; safe order of checks; signs that
  mean stop. No driver install steps, no launch.ini edits, no promises.
- `docs/dev/TEST-ON-XBOX.md`, `plugins/netiso/pc/README.md`,
  `plugins/sdk/README.md`, `plugins/example/README.md`, root `README.md` and
  `docs/dev/PLUGIN-SDK-HANDOFF.md` updated for v2 and the self-test.

## Test results

| Test | Result |
| --- | --- |
| C++98 host `launch_provider_test.cpp` (w64devkit GCC 16.2.0, `-std=c++98 -Wall -Wextra -Werror -pedantic`) | PASS: compile + run; existing provider/path tests plus network identity, offline block, identity mismatch |
| C++98 host `plugin_host_test.cpp` (same flags) | PASS: compile + run; existing SDK tests plus identity helpers, offline/no-probe, relaunch persistence via fake settings, local-copy preference, example plugin |
| ASan/UBSan host builds | SKIPPED: MinGW w64devkit has no libasan/libubsan |
| `py_compile OmniNetISO.py test_bridge.py` | PASS |
| `python -m unittest -v test_bridge` (no source) | PASS: 12 passed, 2 integration skipped |
| Same with `NETISO_TEST_SOURCE` pinned upstream files (hashes re-verified) | PASS: 14/14, including `test_loopback_self_test` |
| `python OmniNetISO.py --self-test --netiso-source ...` | PASS: `PASS:` line, exit 0 |
| `TEST-OMNI-NETISO.cmd` with temporary `LOCALAPPDATA` (real pinned download, no console) | PASS: fetched/verified 7 files, loopback mount/read, `PASS:` line, exit 0 |
| `python tools/check_doc_links.py` | PASS |
| Build script real detection on this machine | PASS: unchanged clear missing-VS2010 error; copy list includes new CMD |
| Real VS2010 + XDK build / XEX2 magic / SHA256 | SKIPPED/FAIL: VS2010 + XDK not installed; no XEX exists |
| Hardware run | SKIPPED: no console; no hardware claims |

Test logs are in the build logs folder on the build laptop (`pass3-*.log`).

## Remaining blockers

1. Authorized Visual Studio 2010 with Visual C++ and the official Xbox 360 XDK
   are not installed on this laptop; the script detects this cleanly and the
   src/main.cpp + src/Launch.cpp source changes have not been compiled yet.
2. GitHub account `ErrorSeib` has pull-only access to `kidseib/omni360`; commits
   are local only. The ZIP bundle/patches let Josh push from a write-enabled
   clone.
3. No hardware test; the optional `netiso-pc:` probe setting and offline tile
   display are source-only until an XEX is built and run on the console.
4. NetISO on BadAvatar/ABadAvatar/XeUnshackle remains unverified by any published
   test (see `BADAVATAR-NETISO.md`).

## Next step for Josh

On a PC with VS2010 C++ and the authorized XDK: fetch the pass 3 commit (or
unpack the bundle), run `powershell -ExecutionPolicy Bypass -File
tools\build_plugin_preview.ps1`, run `TEST-OMNI-NETISO.cmd` on the PC, then
follow `BADAVATAR-NETISO.md` and `TEST-ON-XBOX.md`. When write access is
available, run the two push/PR commands from `PUSH-COMMANDS.txt`.

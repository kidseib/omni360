# Omni360 fork changelog

This changelog covers the plugin-preview fork builds on `master` (kidseib/omni360). Upstream release notes are separate.

## Pass 21 - plugin repo split (2026-12-25)

### Changed
- **Plugin code moved out of the core.** ConnectX (`plugins/connectx`), NetISO and its PC bridge (`plugins/netiso`), the `OmniConnectXHost.xex` boot host source/docs (`native/omni-connectx-host`) and the provider tests moved to `kidseib/omni360-community-plugins` commit `e717db7`. That repository now has per-plugin manifests with files, SHA256 hashes and delivery rules, an updated README and `catalog.json` with `delivery: "source"`.
- **Core plugin host is source-plugin based.** `plugins/PluginRegistry.h` keeps plugin records (id, name, version, installed/enabled/community) and lifecycle; the core registers no descriptors. A build can still register trusted descriptor code with `RegisterPluginDescriptor`. Settings > Plugins lists source offers, installs/removes records and stores `plugin-<id>: ` and `plugin-<id>-version: ` keys in `settings.txt`.
- **Catalog client.** `plugins/catalog/CommunityCatalog.h` accepts schema v1, SDK v2 and `delivery: "source"` with up to 16 offers (id, version, optional name); URLs, download fields, `files` and duplicates are still rejected.
- **Core XEX.** The ConnectX settings screen, host client, network locations and NetISO/ConnectX launch-provider probes were removed from `src/main.cpp` and `src/Launch.cpp`; folder games and NetISO tiles under `Hdd1:\NetISO` still launch as ordinary folder games. Themes and profile looks are unchanged.
- **Tests.** `launch_provider_test`, `plugin_host_test`, `plugin_installer_test`, `community_catalog_test`, `profile_look_test` and `catalog_contract_test.py` updated for source plugins; all pass.
- **Docs.** README, Setup Guide, how-it-works, project-layout, `plugins/sdk/README.md` and `plugins/catalog/README.md` updated. The GitHub handoff is `C:\work\omni360-build\GITHUB-HANDOFF.md` (not in git).

## 0.44.0-plugin-preview.8 — Pass 20 boot-safe host, Pass 19 OmniConnectXHost boot host client

### Pass 20 fixes (docs and host source only; no Omni code change, version stays preview.8)
- **Boot-safe host.** Josh's console black-screened at boot with the first host plugin line. `native/omni-connectx-host/OmniConnectXHost.cpp` is rebuilt from the specialist's pass 6 source: `DllMain` only inits the channel, writes one log line and returns `TRUE`. No thread, no INI read, no module load, no config write at boot. The worker thread, INI read and `connectx.xex` load happen only when Omni calls export 1 (`OmniCxGetChannel`). Channel layout, export 1 and result codes are unchanged, so Omni needs no change. New host XEX: 32768 bytes, SHA256 `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134` (kit only, not in git).
- **Log.** The host writes step lines to `Hdd1:\OmniConnectXHost.log` (ASCII, one line per step, no credentials). After the first boot with the host loaded it holds one `entry reached ...` line; the `Omni called OmniCxGetChannel; starting worker thread` line appears only after Omni opens its ConnectX screen.
- **DashLaunch `Hdd:` path.** DashLaunch recognises `Hdd:`, not `Hdd1:`; a `Hdd1:` plugin line is skipped silently. Every doc, INI example and test step now uses `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`. File paths read by our own code (for example `Hdd1:\OmniConnectXHost.ini`) keep `Hdd1:`.
- **`launch.ini` format and recovery.** `launch.ini` must be plain ASCII because DashLaunch rejects UTF-16. A `launch.ini` at the root of a FAT32 USB stick is read before the HDD one and is the recovery path when a plugin line stops the boot. A `.bak` file is never read by DashLaunch. These notes are in `INSTALL.md`, `TEST-ON-XBOX.md`, `docs/dev/TEST-ON-XBOX.md` and the kit START-HERE.

### Added
- `native/omni-connectx-host/` source and docs only (no XEX, module binary or build output): `OmniConnectXHost.cpp`, `OmniCxChannel.h`, `.def`, `.vcxproj`, `xex.xml`, `build.ps1`, `README.md`, `INSTALL.md`, `TEST-ON-XBOX.md`, `HOST-DESIGN.md`. Specialist work on the host is credited in the commit message.
- `plugins/connectx/ConnectXHostClient.h/.cpp`: Omni finds `OmniConnectXHost.xex` with `XexGetModuleHandle` and `XexGetProcedureAddress(h, 1, &fn)`, validates the host limits (server 1-15, share 1-127, user 0-63, password 0-14, printable ASCII, no TAB, empty user/password for a Guest share), builds the UTF-16LE channel request, polls the response with a 15 s timeout, and never reports success unless the host reports `state == OCX_MOUNTED && lastResult == OCX_OK` for Connect or `state == OCX_IDLE && lastResult == OCX_OK` for Disconnect.
- Plain error messages for module not found, config write failed, mount link failed, `ConnX:\Xbox360\System` did not open, host busy, timeout, wrong password, share not found and access denied. Absent host says the host is not running.
- Settings shows the live host status line from the channel (for example `Host: Ready. ConnectX module loaded`) before the first Connect. Disconnect goes through the host; the host deletes only the `ConnX:` link it created.
- `ConnX:` support in path validation, network library locations, scanning, provider claims and launch, alongside the existing `ConX:` alias. Default ConnectX folder is `ConnX:`; saved `ConX:` locations keep working.
- Host client test `plugins/tests/connectx_host_client_test.cpp` for validation, UTF-16LE message building, timeout and busy with a fake clock/host, result/status mapping and absent host.
- `native/omni-connectx-host/INSTALL.md` documents the exact `Hdd1:\OmniConnectXHost.ini`, the one `launch.ini` plugin line and the one-step rollback.

### Credentials and NAND warning
- The password lives only in the session and in the host channel message; it is never written to `settings.txt`, logs or any file. Omni wipes its session copy after Connect; the host wipes the channel copy after every operation.
- The ConnectX module has no credential input except the SMB config field. The host therefore saves the old category 3 / index 0x10 bytes in RAM, temporarily writes `"<Computer>\<Share>\t<User>\t<Pass>\t"` with `ExSetXConfigSetting(3, 0x10, ...)` while connected, and restores the saved bytes on Disconnect. A crash or power loss while connected can leave the password in that setting until the next Connect and Disconnect (or Restore).
- No-password route: for a Guest share, leave Username and Password empty; the module sends its built-in Guest defaults. This depends on Windows Guest sharing settings.

### Still unproven on hardware
- The host XEX (32768 bytes, SHA256 `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134` since pass 20) and the full boot-to-game path are tested on PC contract tests only. The first host build black-screened at boot on Josh's console; the pass 20 boot-safe build has not been run on a console yet. Josh's ordered checklist is in `docs/dev/TEST-ON-XBOX.md`.
- `plugins/connectx/ConnectXMount.h` remains the old marked seam; the Connect button now uses the host client instead.

## 0.44.0-plugin-preview.7 — Pass 18 network library locations

### Added
- Settings → Library → **Network locations**: add one or more already-mounted network paths such as `ConX:` or `ConX:\Games`, persisted as `network-games-path:` lines in `settings.txt` with a clear network flag.
- **Rescan**, **Edit** and **Remove** for each network location; per-row availability shows **Connected**, **share not connected**, or the plain-words detector `no ConX: drive: a ConnectX host (Aurora/FSD plugin, or the Omni host once built) must be running`.
- The ConnectX plugin row shows the same no-host message when no `ConX:` drive is present.
- Extracted Xbox 360 games on network locations are scanned by `default.xex` through the same GodConvert metadata path as local folder games, including several games per share, nested folders, rescan adds/removes, and skipping half-copied or unreadable folders.
- Network games appear in the normal game library with the existing `(ConnectX)` tag, normal sort/filter/search/detail page, and normal launch. A local copy takes precedence over the same network game.
- Network records keep their `ConX:` folder path in the library cache so relaunch does not rescan from scratch.
- Launch checks the share and file live, starts the recorded folder's `default.xex`, and returns to the dashboard with a plain message if the share or file is gone. It never creates, changes or disconnects a mount Omni did not create.
- Host test `plugins/tests/network_library_test.cpp` for the location model, persistence, availability reasons, extracted-game scanner and library merge/tag/search/detail/launch-path expectations.

### Changed
- ConnectX network library locations scan and launch independently of the ConnectX plugin switch; NetISO and existing ConnectX/NetISO plugin tests keep their existing gates.
- Version string `0.44.0-plugin-preview.7`.

### Still blocked / not verified on hardware
- Native ConnectX SMB mounting remains blocked (title cannot load the module, host glue unreleased, config NAND-backed, SMB1-only). This build uses any `ConX:` mount that already exists.
- PC host tests do not prove real SMB reads, streaming, artwork loading or game launch from a share on an Xbox. Josh's preview.7 checklist is in `docs/dev/TEST-ON-XBOX.md`.

## 0.44.0-plugin-preview.6 — Pass 17 merge and fixes

- Merged Josh's preview.5 plugin work and upstream `JustGillin/omni360` `0.44.0-beta`.
- Removed the `game:\connectx.cred` password file; ConnectX password is session-only.
- Reopening Settings retries failed community sources.
- Native ConnectX mounting remains blocked.

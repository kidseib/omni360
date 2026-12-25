# Omni360 fork changelog

This changelog covers the plugin-preview fork builds on `master` (kidseib/omni360). Upstream release notes are separate.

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

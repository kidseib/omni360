# Upstream sync — fork master on upstream 0.42.0-beta

Date: 2026-12-23. Fork: `kidseib/omni360`. Upstream: `JustGillin/omni360`,
`master` at `3afd9d9` ("Merge branch 'port-wallpapers'", version 0.42.0-beta,
34 commits ahead of the fork's old `master` at `1bc17e4`).

## Branches and commits

- `master`: current. Upstream 0.42.0-beta plus the plugin preview work
  (plugin SDK v2, plugin host, Settings > Plugins, example plugin, NetISO tile
  adapter, offline probe, pass 4-7 changes and PC bridge). Merged through a
  pull request after the Docs link check passed.
- `windows/plugin-preview`: the handoff branch from the Windows build PC
  (passes 1-7 through `b9292af`), kept for history.
- `experimental/plugin-sdk`: the original three-commit prototype branch from
  `1bc17e4`; its work is included through the pass branch.

`CURRENT_VERSION` is `0.42.0-plugin-preview.1`. The fork's update check stays
on `kidseib/omni360` releases (both the API URL and the releases page link).

## What came from upstream 0.42.0-beta

- Library cache written off the UI thread, custom covers read once, failed
  spines not retried (`LibraryCache.cpp`, `CoverArt.cpp`, `main.cpp`).
- Dev and beta builds kept apart from retail when a folder holds several XEXs.
- Store version details, Install with update and DLC, and wording without
  DashLaunch.
- Ports additions (Resident Evil 4, Killer Instinct, Virtua Fighter, Half-Life,
  Hexen II, GTA III, Vice City, Sega Rally, Star Fox 64, Super Mario Sunshine,
  Tomb Raider) and LaunchBox art.
- Theme Store page, background music (`minimp3`, `MusicPlayer.cpp`), Personalize
  headings, memory units in Files, release notes in About, and language
  updates.

## Overlap resolutions

- `src/settings.h`: version conflict resolved to `0.42.0-plugin-preview.1`.
- `src/Launch.cpp` / `src/Launch.h`: kept upstream's `FinishLibraryCacheWrite`
  before every launch path (including `LaunchExecutable`, `LaunchPackage`,
  `LaunchByDriveName`, `LaunchIndieGame`, disc, dashboard, Avatar Editor) and
  `LivestrongOn`. Our plugin preflight still runs before trainers and
  executable overrides; NetISO tiles only start through `default.xex`; disabled
  or blocked tiles never reach a launch call. The firewall/offline probe is
  still a worker thread with a cached answer.
- `src/main.cpp`:
  - Settings rewrites keep `SettingsGetsWholeLine`, so `SetSettingsValue` and
    `WriteSettingsLines` still preserve unknown, malformed, long and binary
    lines byte for byte while using upstream's settings cache and batch write.
  - `MergeNewGames` keeps the local-over-network preference (including unknown
    media/disc IDs) ahead of upstream's disc and no-media-ID rules.
  - `ReadLibrary` still appends `(NetISO offline)` from `PluginGameOffline`.
  - `FillStorageRequest` still excludes network tiles and network roots from
    Storage totals and removal.
  - Settings > Plugins, the sidebar name, the toggle/diagnostic rows and their
    cases are kept beside upstream's new Settings sections.
  - Launch guard calls remain in `PlayLibraryGame` (used by library, Home and
    Store play paths), `PlayApp` and `FilesInput`. Upstream's Store install
    flow is unchanged; installed titles start through the guarded
    `PlayLibraryGame`.
- `XboxTLS2.vcxproj`: kept upstream's `MusicPlayer.cpp`, `minimp3` and music
  `AdditionalSections`; kept the fork's `VCTargetsPathFallback`, full-path
  `Bundler.exe` and no-deploy `ExcludedFromBuild` on the Release | Xbox 360
  Deploy item.
- `src/UpdateCheck.cpp` / `.h`: kept upstream's release-notes history and the
  fork's `kidseib/omni360` release channel.

## Checked on the sync PC (2026-12-23)

- C++ host tests with MSVC 19.44 (`cl /W4 /EHsc`): `launch_provider_test` and
  `plugin_host_test` both compile and pass.
- PC bridge: `python -m py_compile` passes; `python -m unittest -v test_bridge`
  passes 12 tests with 2 integration tests skipped, and 14/14 with
  `NETISO_TEST_SOURCE` set to the pinned cached files.
- `python OmniNetISO.py --self-test` passes both with the pinned download and
  with `--netiso-source` (loopback mount/read, no Xbox used).
- `python tools/check_doc_links.py` passes.
- No Visual Studio 2010 and no Xbox 360 XDK are installed on the sync PC, so
  the XEX was **not** rebuilt here. The pass 7 XEX
  (`0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`) is from
  commit `14b2b53`, before this merge.

## Still to check on the XDK PC / Xbox

1. Rebuild `Omni360.xex` from `master` with `tools\build_plugin_preview.ps1`,
   record the new SHA256 and run `docs/dev/TEST-ON-XBOX.md`. The pass 7 XEX
   does not include upstream 0.42.0-beta.
2. On console, confirm the upstream 0.42.0-beta features still work with the
   plugin build: background music with the NetISO probe thread, library cache
   write flush before launch, dev/beta build selection, Store install with
   update and DLC, and the new Settings sections beside Plugins.
3. Confirm `Hdd1:\NetISO` still shows one launcher tile per title and that a
   local copy still wins over its network tile.
4. Hardware is NOT TESTED: pass 7 launch, Settings > Plugins persistence, SDK
   diagnostics, example plugin, local game, NetISO tile scan, disabled block,
   offline tile and message, network boot/gameplay, Guide return, server-off
   behaviour, Storage exclusion and local-copy preference.

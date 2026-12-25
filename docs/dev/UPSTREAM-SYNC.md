# Upstream sync — fork master on upstream 0.43.0-beta

Date: 2026-12-24. Fork: `kidseib/omni360`. Upstream: `JustGillin/omni360`,
`master` at `b7fd1a9` (tag `v0.43.0-beta`), 6 commits after the 0.42.0-beta sync
(`3afd9d9`).

## Branches and commits

- `master`: current. Upstream 0.43.0-beta plus the plugin preview work (plugin
  SDK v2, plugin host, Settings > Plugins, example plugin, NetISO tile adapter,
  offline probe, pass 4-7 changes and PC bridge). Merged through a pull request
  after the Docs link check passed.
- `sync/upstream-0.43-plugin-preview.2`: the sync branch merged into `master`.
- `windows/plugin-preview`: the handoff branch from the Windows build PC
  (passes 1-7 through `b9292af`), kept for history.
- `experimental/plugin-sdk`: the original three-commit prototype branch from
  `1bc17e4`; its work is included through the pass branch.

`CURRENT_VERSION` is `0.43.0-plugin-preview.2`. The fork's update check stays
on `kidseib/omni360` releases (both the API URL and the releases page link).

## What came from upstream 0.43.0-beta

- `b7fd1a9` Version 0.43.0-beta (version line only).
- `e738fda` (PR #155) Home: skip the clip update when the camera reset runs
  after Suspend (`GameListUI.cpp`).
- `e209711` (PR #154) Files: merge folders copied or moved into an existing
  folder (#114): new files and subfolders go in, existing files are kept, and a
  move leaves the conflicting originals at the source (`FileJobs.cpp/.h`,
  `Strings.def`, language files and `LanguagePacks.h`).
- `7c22d8e` `CODEOWNERS` note (upstream file kept; it only applies if a
  ruleset requires code-owner review).
- Two new strings and the matching translations, the README "Merge folders"
  line and the Files paragraph in `docs/how-it-works.md`.
- Merge commits `fa891e2` (#155) and `2ccfb91` (#154).

## Overlap resolutions for 0.43

- `src/settings.h`: the only conflict was `CURRENT_VERSION` (our
  `0.42.0-plugin-preview.1` against upstream's `0.43.0-beta`). Resolved to
  `0.43.0-plugin-preview.2`. No plugin setting lives in this file; the plugin
  settings code in `src/main.cpp` is untouched.
- `FileJobs.cpp/.h` and `GameListUI.cpp` came in from upstream clean; the fork
  does not modify them. All plugin/NetISO files, `src/main.cpp`,
  `src/Launch.cpp/.h`, `src/UpdateCheck.cpp/.h`, `XboxTLS2.vcxproj` and the
  fork docs are kept (44 files changed against upstream, the same fork delta as
  the 0.42 sync plus the version line).

## Checks run on the sync PC (2026-12-24)

- C++ host tests with MSVC 19.44 (`cl /W4 /EHsc`): `launch_provider_test` and
  `plugin_host_test` both compile and pass ("Launch provider tests passed",
  "Plugin host and diagnostic tests passed", exit 0).
- PC bridge: `python -m py_compile OmniNetISO.py test_bridge.py` passes;
  `python -m unittest test_bridge` runs 14 tests, OK with 2 skipped without a
  source folder, and 14/14 OK with `NETISO_TEST_SOURCE` set to the pinned
  cache.
- `python OmniNetISO.py --self-test` passes (loopback mount/read, no Xbox
  used), both with the pinned download and with `--netiso-source`.
- `python tools/check_doc_links.py` passes (44 Markdown files).
- `git diff --check` clean; leak scan for personal paths, emails and tokens
  clean.
- XEX build: **not built on the sync PC**. ErrorPC has no Visual Studio 2010
  and no Xbox 360 XDK; `tools/build_plugin_preview.ps1` stops with
  `ERROR: Missing Microsoft Visual Studio 2010 with Visual C++`. The 0.43
  upstream changes to `FileJobs.cpp` and `GameListUI.cpp` are Xbox/Windows
  target code and were not compiled on the sync PC. Josh built the merged
  tree on the build PC; see the next section.

## Build and release — 0.43.0-plugin-preview.2 (2026-12-24)

Josh built `Omni360.xex` from `master` commit
`6e7770e3439211bf7b58d92bdf53e8e86f720fe3` on the build PC
(`DESKTOP-LVRBHCQ`) with Visual Studio 2010 Ultimate and Xbox 360 XDK
2.0.21256.3. MSBuild exit 0, 0 warnings, 0 errors, no source changes.

- Size: 21,843,968 bytes
- SHA256: `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`
- `BUILD-INFO.txt` commit matches `6e7770e`; first 4 bytes `XEX2`; Title ID
  `0xFFFF0360`.
- Version string `0.43.0-plugin-preview.2` (from `src/settings.h`; the XEX is
  compressed, so the string is not plain text inside it).
- PC gates on the build PC: host tests pass, 14 bridge tests pass,
  `--self-test` PASS, doc links pass (44 files).
- Published as prerelease `v0.43.0-plugin-preview.2` at
  <https://github.com/kidseib/omni360/releases/tag/v0.43.0-plugin-preview.2>
  with `Omni360.xex` and `BUILD-INFO.txt`, tag on `6e7770e`. Not signed for
  in-app updates. `v0.41.0-plugin-preview.1` is unchanged.
- Xbox hardware: **NOT TESTED** for this build.

The Xbox hardware test record below is for the pass 7 release only.

## Xbox hardware test record (2026-12-24)

Josh tested preview release `v0.41.0-plugin-preview.1` on his real Xbox 360
(`Omni360.xex`, SHA256
`0d4a89838459f1ff74a95b7029d26a199a5b5ae704b0f34d33a1b126ad5f66f3`, built from
`14b2b53` before the 0.42 and 0.43 merges):

- **PASS** — the dashboard started (`v0.41.0-plugin-preview.1`).
- **PASS** — Settings > Plugins shows the "Network games (NetISO)" toggle.
- **PASS** — the toggle can be switched on and off.

Still **NOT TESTED**: NetISO tile scan and launch (no game was launched through
a NetISO tile), disabled-plugin block, offline check, SDK diagnostics (no
result reported), Example plugin, toggle persistence after relaunch, local game
launch, Local-copy preference, Storage exclusion, server-off behavior, PC
bridge against the console, and the rest of `TEST-ON-XBOX.md`.

## Still to do

1. Done (2026-12-24): `Omni360.xex` was built from `master` `6e7770e` on the
   build PC and published as prerelease `v0.43.0-plugin-preview.2` with
   `Omni360.xex` and `BUILD-INFO.txt`. `v0.41.0-plugin-preview.1` is
   unchanged. See "Build and release" above.
2. On the console, run `TEST-ON-XBOX.md` on `v0.43.0-plugin-preview.2`: NetISO tile scan and
   launch, disabled-plugin block, offline tile and message, SDK diagnostics,
   Example plugin, toggle persistence, local game, server-off behavior, Storage
   exclusion and local-copy preference.
3. Check the 0.43 fixes alongside the plugin build: Home camera reset after
   suspend, Files merge folders (folders merge and keep existing files; a move
   leaves conflicting originals; files still refuse to overwrite). Also check
   the 0.42 features carried in master (library cache off the UI thread, Store
   version details and DLC, background music, dev/beta build selection).

## Previous sync — upstream 0.42.0-beta (2026-12-23)

Fork `master` was merged with upstream `master` at `3afd9d9` (version
0.42.0-beta, 34 commits ahead of the fork's old `master` at `1bc17e4`) through
PR #1 after the Docs link check passed. `CURRENT_VERSION` then was
`0.42.0-plugin-preview.1`.

What came from upstream 0.42.0-beta:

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

Overlap resolutions for 0.42:

- `src/settings.h`: version conflict resolved to `0.42.0-plugin-preview.1`.
- `src/Launch.cpp` / `src/Launch.h`: kept upstream's `FinishLibraryCacheWrite`
  before every launch path (including `LaunchExecutable`, `LaunchPackage`,
  `LaunchByDriveName`, `LaunchIndieGame`, disc, dashboard, Avatar Editor) and
  `LivestrongOn`. Our plugin preflight still runs before trainers and
  executable overrides; NetISO tiles only start through `default.xex`; disabled
  or blocked tiles never reach a launch call. The firewall/offline probe is
  still a worker thread with a cached answer.
- `src/main.cpp`: settings rewrites keep `SettingsGetsWholeLine`, so
  `SetSettingsValue` and `WriteSettingsLines` still preserve unknown,
  malformed, long and binary lines byte for byte while using upstream's
  settings cache and batch write. `MergeNewGames` keeps the local-over-network
  preference (including unknown media/disc IDs) ahead of upstream's disc and
  no-media-ID rules. `ReadLibrary` still appends `(NetISO offline)` from
  `PluginGameOffline`. `FillStorageRequest` still excludes network tiles and
  network roots from Storage totals and removal. Settings > Plugins, the
  sidebar name, the toggle/diagnostic rows and their cases are kept beside
  upstream's new Settings sections. Launch guard calls remain in
  `PlayLibraryGame` (used by library, Home and Store play paths), `PlayApp` and
  `FilesInput`. Upstream's Store install flow is unchanged; installed titles
  start through the guarded `PlayLibraryGame`.
- `XboxTLS2.vcxproj`: kept upstream's `MusicPlayer.cpp`, `minimp3` and music
  `AdditionalSections`; kept the fork's `VCTargetsPathFallback`, full-path
  `Bundler.exe` and no-deploy `ExcludedFromBuild` on the Release | Xbox 360
  Deploy item.
- `src/UpdateCheck.cpp` / `.h`: kept upstream's release-notes history and the
  fork's `kidseib/omni360` release channel.

The sync PC checks on 2026-12-23 passed (host tests, PC bridge tests and
self-test, doc links). No VS2010 or XDK was on that PC, so the pass 7 XEX
(`0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`, commit
`14b2b53`) remained the only XEX and predates the 0.42 merge.

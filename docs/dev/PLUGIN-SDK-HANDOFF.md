# Experimental plugin SDK and network library handoff

Status: source-level launch contract v2, compiled-in plugin host, Settings > Plugins, example plugin, NetISO tile adapter and PC bridge. Pass 7 built `Omni360.xex` from commit `14b2b53`. On 2026-12-24 that XEX started on Josh's Xbox 360 and Settings > Plugins showed the "Network games (NetISO)" toggle, which can be switched on and off; the rest of the hardware test list is NOT TESTED. Upstream 0.42.0-beta and 0.43.0-beta are merged into fork `master`; `CURRENT_VERSION` is `0.43.0-plugin-preview.2`. Josh built `Omni360.xex` from `master` commit `6e7770e` on 2026-12-24 (21,843,968 bytes, SHA256 `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`, `BUILD-INFO.txt` matches) and published it as prerelease `v0.43.0-plugin-preview.2`; that build is NOT TESTED on Xbox yet. See `WINDOWS-PASS-7.md` and `UPSTREAM-SYNC.md`.

## Verified upstream architecture

- Omni360 is AGPL-3.0, and its documented build requires Visual Studio 2010 with the official Xbox 360 XDK.
- Its library already discovers extracted games by their local XEX and has a common launch path.
- [NetISO Manager](https://github.com/HB-Agadir/NetISO-Manager) (GPL-3.0) uses local per-title launcher tiles and cOz's NetISO system driver to mount a virtual disc, reading it from the host PC while the title runs. Its stated support is RGH/JTAG. The existing launcher handles the mount after Omni360 hands off.
- Keep the historical attribution and licence; do not bundle or assume a licence for third-party XEX binaries.

## Next phases

1. Build the original fork and the experimental branch with the same authorised XDK toolchain. Stage the candidate separately, launch as an app, retain the original dashboard. Log and verify ordinary local folder/package launch behaviour.
2. On known-supported RGH/JTAG hardware, configure the existing NetISO Manager and use a small, owned game backup. Check that the tile appears with the correct title ID; launch it, play through live disc reads, open Guide, return to Omni360, launch a local game, repeat. Disconnect the PC and confirm graceful failure/recovery. Repeat with the console's softmod **only after** verifying plugin-loading support; do not auto-install or edit launch.ini.
3. Add explicit network-provider identity, settings, disable/uninstall semantics and offline status to the library. Preserve stable game IDs, prefer local copies and keep network entries out of local storage/deletion accounting. No filesystem or kernel driver is loaded from untrusted manifests.
4. Move PC discovery and catalog sync into the existing helper or a separate LAN-only sidecar, with explicit user-selected roots and access limited to the local network. No SMBv1 dependency or WAN exposure. Reuse NetISO protocol only after interoperability tests. NAS share roots can be mounted on that host.
5. Expand the SDK to library enumeration and configuration hooks. A source-level registration table is intentional for v1; versioned external XEX ABI and permissions require separate design and hardware testing. Native third-party XEX code is not sandboxed. Treat all executable modules as trusted code and make loading explicit, never automatic.

Host test command (from repo root):

```sh
g++ -std=c++98 -Wall -Wextra -Werror -pedantic plugins/tests/launch_provider_test.cpp -o /tmp/omni-plugin-test
/tmp/omni-plugin-test
```

## PC bridge increment

Omni NetISO 0.1.0-preview now lives under `plugins/netiso/pc/`. It uses pinned, verified upstream NetISO Manager components, syncs local launcher tiles through Omni360 FTP without Aurora scripts, and serves the selected console on the private LAN. The 10 PC tests include a real protocol mount/read on loopback with synthetic disc data. Next: Windows GUI smoke test, RGH/JTAG console test (including stock Omni360 scan), then safe BadAvatar/XeUnshackle validation and an authorised XDK build. Do not claim either platform is hardware verified yet.


## Plugin host increment
The next source increment adds a compiled-in descriptor registry, persistent default-off settings, Settings > Plugins, and a read-only SDK diagnostic. Managed NetISO launch guard explicitly blocks when disabled. C++98 provider and host suites passed with ASan/UBSan; all ten PC bridge tests passed. No XEX or physical Xbox verification yet. Follow the [Windows agent mission](LOCAL-AGENT-MISSION.md) and [manual Xbox checklist](TEST-ON-XBOX.md).

## Pass 3 increment (SDK v2, source-level)
Next phases 3 items that need no XDK are now in source and host tests: explicit network-provider identity (`NetworkIdentity` on descriptor and provider, `networkName`), persisted enable/disable via `LoadPluginSettings`/`SavePluginEnabled`, offline state (`Services.networkReachable`, `LaunchPlan.offline`, `(NetISO offline)` tile tag, blocked launch before file checks), network tiles excluded from Storage totals/removal and local-copy preference via `PreferLocalNetworkCopy`. A minimal `plugins/example` plugin ships with a three-step README. The PC bridge adds `--self-test` / `TEST-OMNI-NETISO.cmd` loopback check. `docs/dev/BADAVATAR-NETISO.md` records known facts, unknowns, safe order and stop signs. Source changes in `src/Launch.cpp` and `src/main.cpp` still need the authorized VS2010 + XDK build before any console test. See `WINDOWS-PASS-3.md`.

## Pass 4 increment (review pack and hardening)
`REVIEW-PACK.md` gives a reviewer the branch changes, risks, test evidence, hardware questions, licensing and next actions. Pass 4 fixes the offline probe blocking the UI/launch path (now a worker thread with cached answer), same-title local/network collisions with missing media/disc IDs, settings rewrites splitting long or malformed lines, and network roots in Storage. Six-patch and bundle restore checks reproduce `25e65ca`'s tree in fresh clones. Source changes still need the authorized VS2010 + XDK build before any console test. See `WINDOWS-PASS-4.md`.

## Pass 5-7 increment (toolchain and pass 7 XEX)
Pass 5 and 6 searched for VS2010 and the Xbox 360 XDK; none was installed and no XEX was built. Pass 7 installed VS2010 Ultimate with Visual C++ 2010 and XDK 2.0.21256.3 on the build PC on Josh's confirmation that the XDK is his licensed copy, fixed the build script and vcxproj steps, and built `Omni360.xex` from `14b2b53` (18,337,792 bytes, SHA256 `0D4A89838459F1FF74A95B7029D26A199A5B5AE704B0F34D33A1B126AD5F66F3`, Title ID `0xFFFF0360`). Host tests, PC bridge tests and the loopback self-test pass. On 2026-12-24 the pass 7 XEX started on Josh's Xbox 360 and Settings > Plugins showed the "Network games (NetISO)" toggle, which can be switched; the rest of the hardware test list is NOT TESTED. See `WINDOWS-PASS-7.md`.

## Upstream sync (after pass 7)
Upstream JustGillin/omni360 `master` was merged into the plugin work at 0.42.0-beta (`3afd9d9`) and then 0.43.0-beta (`b7fd1a9`); fork `master` carries upstream plus the plugin preview. `CURRENT_VERSION` is `0.43.0-plugin-preview.2`. The pass 7 XEX predates both merges; on 2026-12-24 it started on Xbox and showed the Settings > Plugins toggle (rest NOT TESTED). A new XEX was built from `master` `6e7770e` on 2026-12-24 (SHA256 `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`) and published as prerelease `v0.43.0-plugin-preview.2`; it includes upstream 0.42.0-beta and 0.43.0-beta plus the plugin work and is NOT TESTED on Xbox yet. Overlap resolutions and things to check are in `UPSTREAM-SYNC.md`.

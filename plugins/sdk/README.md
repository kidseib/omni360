# Omni plugin SDK v2 (experimental)

This is a compile-time, C++98, trusted source SDK, not a runtime plugin loader
or ABI for third-party XEXs. See `PluginHost.h` and `LaunchProvider.h`.

Omni360 ships no bundled plugins and no bundled plugin catalog, and the core
dashboard compiles no plugin providers. `../PluginRegistry.h` starts with no
descriptors; an embedding build can call `RegisterPluginDescriptor` with
trusted descriptor code. Plugin offers come from user-added community catalog
sources (`delivery: "source"`); see [catalog v1](../catalog/README.md).
ConnectX, NetISO and the other plugins live in the separate community plugins
repository: https://github.com/kidseib/omni360-community-plugins

A plugin defines a `PluginDescriptor` with version, sizeof, unique id, display
strings, unique settings key (including `": "`), default enable state (off),
optional paired claims/provider functions, optional synchronous diagnostic
callback, and an explicit network identity. Register it with `RegisterPluginDescriptor` in the build that embeds it.
Metadata drives Settings > Plugins; installation from a source records the
plugin from the catalog (off);
Enable is separate. Lifecycle values in `settings.txt` are `not-installed`,
`off`, `yes`, `community-off` or `community-on`, reloaded by
`LoadPluginSettings` and written through `ApplyPluginAction`. A newer catalog
offer gives the installed row an **Update** action; it records the offered
version in `plugin-<id>-version: ` and never downloads code. Existing explicit
`yes`/`on`/`1` and `off` settings migrate without changing the user's choices.

## Launch provider contract (v2)

- `claims` is pure and cheap; it runs even while a provider is disabled so a
  disabled plugin still reserves its folders. `prepare` is not invoked while
  disabled and a disabled network provider is never probed.
- `LaunchProvider` and `PluginDescriptor` both carry `networkIdentity`
  (`NetworkNone`, `NetworkNetIso`, `NetworkConnectX`) and must agree; a mismatch blocks with
  "incompatible network-provider identity". Network descriptors also carry a
  static `networkName` (for example `"NetISO"`).
- `Services.networkReachable` is optional. When a network provider is enabled
  and the callback returns false, the host returns `BlockLaunch` with
  `offline = true` and a plain offline message before any local file read. The
  callback may be NULL for hosts without a probe; the Xbox host requires a
  readable `ConX:` mount for ConnectX and treats an unconfigured NetISO address
  as unknown.
- Block on conflicts or incompatible providers; fall through only when
  unclaimed. The host owns `default.xex` construction and launch; providers
  cannot supply executable paths.
- `PreferLocalNetworkCopy` encodes the library rule: when a local copy and a
  network tile are the same release (title ID, media ID, disc number), the
  local copy always wins.
- `IsNetworkPlugin`, `NetworkIdentityForFolder` and `NetworkManagedFolder` let
  the library show offline state and keep network tiles out of local storage
  totals and removal accounting.
- Diagnostic results contain a bool and static message and run only when the
  plugin is enabled.

The provider implementations are in the community plugins repository:
`plugins/netiso/NetIsoLaunchProvider.h` (launcher adapter),
`plugins/connectx/ConnectXLaunchProvider.h` (extracted folder adapter),
`plugins/connectx/ConnectXConfig.h` (settings validation) and
`plugins/connectx/ConnectXMount.h` (marked native mount seam).
Do not load native binaries from untrusted manifests. Native code must be
reviewed and rebuilt with the authorized Xbox 360 toolchain. The console UI is
in `Omni360.xex`; the latest hardware-confirmed build is
`v0.43.0-plugin-preview.2`, which started on Josh's Xbox 360 and showed a
working NetISO toggle. Builds after that are host-tested only.

For network setup and console acceptance checks, see
[`docs/dev/CONNECTX-NETISO.md`](../../docs/dev/CONNECTX-NETISO.md) and the
[hardware checklist](../../docs/dev/TEST-ON-XBOX.md).

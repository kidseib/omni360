# Omni plugin SDK v2 (experimental)

This is a compile-time, C++98, trusted source SDK, not a runtime plugin loader
or ABI for third-party XEXs. See `PluginHost.h` and `LaunchProvider.h`.
A plugin defines a `PluginDescriptor` with version, sizeof, unique id, display
strings, unique settings key (including `": "`), default enable state, optional
paired claims/provider functions, optional synchronous diagnostic callback, and
an explicit network identity. Register it in `../PluginRegistry.h` and add to
`BuiltinPlugin`. Metadata drives Settings > Plugins. Plugins are initially available but not installed. Install registers the bundled
provider (off); Enable is separate. The single lifecycle value in settings.txt
is `not-installed`, `off` or `yes`, reloaded by `LoadPluginSettings` and written
through `ApplyPluginAction`. Existing explicit yes/on/1 and off settings migrate
without changing the user's choices. See [catalog v1](../catalog/README.md).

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
  readable ConX: mount for ConnectX and treats an unconfigured NetISO address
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

See `../example/ExamplePlugin.h` and `../example/README.md` for a minimal plugin
and the three-step add procedure; `../netiso/NetIsoLaunchProvider.h` for the
launcher adapter; `../connectx/ConnectXLaunchProvider.h` for the extracted
folder adapter; `../diagnostics/DiagnosticsPlugin.h` for a read-only
diagnostic. Do not load native binaries from untrusted manifests. Native code
must be reviewed and rebuilt with the authorized Xbox 360 toolchain. The
console UI is in `Omni360.xex` release `v0.43.0-plugin-preview.2`, built from
fork `master` `6e7770e` on 2026-12-24; Josh confirms that build starts on Xbox and the NetISO toggle works. The
earlier pass 7 build (`v0.41.0-plugin-preview.1`, commit `14b2b53`) started on
Josh's Xbox 360 on 2026-12-24 and Settings > Plugins showed the "Network games
(NetISO)" toggle, which can be switched on and off. The rest of the console
test list is NOT TESTED.

For the separate network setup and console acceptance checks, see
[`docs/dev/CONNECTX-NETISO.md`](../../docs/dev/CONNECTX-NETISO.md).


The community source preview supports user-added public raw GitHub catalogs.
Only exact known provider IDs and bundled versions may be registered. See
[community source setup](../catalog/README.md). The official source is unset;
no executable package or driver is downloaded. Source-origin installations
use community-off/community-on and are gated by the opt-in.

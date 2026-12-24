# ConnectX and NetISO — network providers

This source change adds a separate, disabled-by-default ConnectX provider in
Settings > Plugins. It does not replace NetISO. Both switches and library
settings are shared dashboard settings, not per-profile appearance settings.

## ConnectX (extracted Xbox 360 games)

- Prerequisite: a legally available compatible ConnectX system module already
  running and mounting a private SMB share as the **ConX:** drive. Omni does
  not distribute, install, patch, load or reverse-engineer the proprietary
  module or set up a share. No XEX ABI or undocumented ordinal is assumed.
  Compatibility with RGH/JTAG versus BadAvatar/XeUnshackle is unverified.
- Put your own extracted disc folders on that share, for example
  **ConX:\Games\Example\default.xex**. ISO files, GOD/STFS packages and
  original Xbox executables are not handled by this provider.
- Settings > Plugins > Network games (ConnectX): Install (stays off), Enable, then configure the
  mounted folder (ConX: or ConX:\Games). A cached background mount probe
  reports whether the drive can be read. A reachable mount triggers a
  library rescan. Choose a game in the normal library; the host validates
  the folder, verifies its default.xex and launches via the ConX: path.
- ConnectX often depends on obsolete SMB1. Do not expose SMB to the internet,
  or weaken the security of a general-purpose PC just to test this. Use an
  isolated, private, restricted read-only test share if a compatible setup
  already exists. The dashboard does not collect SMB credentials.
- The adapter has been tested on the host, but actual mounting, game
  launch, streaming performance and disconnect behavior still need a real
  Xbox and compatible driver. A slow SMB call during a scan or launch may
  still block; the mount probe is independent of the dashboard draw loop.

## NetISO (existing manager/ISO launcher)

- Use the existing NetISO Manager and compatible console driver; the PC
  helper is under plugins/netiso/pc. Follow its README and the existing
  docs/dev/BADAVATAR-NETISO.md before testing. Do not modify the console's
  boot configuration just to try this dashboard.
- The existing Hdd1:\NetISO layout uses one folder per title, containing
  netiso.cfg and default.xex. The dashboard scans valid direct tiles only.
- Settings > Plugins > Network games (NetISO): Install (stays off), Enable and configure the PC's
  private IPv4 address, or leave it blank to preserve the unconfigured
  launcher behavior. The port 4323 check only indicates TCP reachability,
  not a successful mount or verified game compatibility.
- Changing the server ignores delayed replies for the previous address.
  Offline status is displayed dynamically rather than saved in game names.
  Both network providers are kept out of local storage/removal accounting,
  and a local duplicate keeps priority over a remote copy.

## Host tests

From the repo root, build each of the three launch SDK tests using
g++ -std=c++03 -Wall -Wextra -pedantic -Werror <test.cpp> -o test
and run the executable:
plugins/tests/launch_provider_test.cpp, plugins/tests/plugin_host_test.cpp,
plugins/tests/connectx_provider_test.cpp. All three passed for this source
change. The NetISO PC bridge's 14 Python tests also passed, including an
actual pinned-server loopback protocol test. These are not console tests.

## Before a release

Build with the authorized Windows Xbox 360 XDK, in a separate test folder.
Verify both providers independently and together, toggle persistence,
scan, valid and invalid games, no-driver and server-off behavior, recovery
after reconnect, local duplicate preference, storage exclusion, and no
automatic modification of launch.ini or NAND. Test on the user's actual
softmod before declaring compatibility. The prior downloadable preview
does not contain these new changes.

Installer candidate: ConnectX probes the selected library folder rather than only the drive root. A delayed result from a previous folder or disabled provider is discarded. The installer registers the bundled adapter only; it will not install or alter the ConnectX or NetISO drivers. See [catalog v1](../../plugins/catalog/README.md).

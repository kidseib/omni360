# ConnectX and NetISO — network providers

Omni360 has two separate, disabled-by-default network providers in Settings >
Plugins. They are installed only from a user-added community catalog source;
no bundled plugins or bundled catalog are shipped. Both switches and library
settings are shared dashboard settings, not per-profile appearance settings.

## ConnectX (extracted Xbox 360 games)

- Today Omni360 does not connect to the PC itself. A legally available
  compatible ConnectX module mounts the SMB share as the **ConX:** drive, and
  Omni360 only reads that folder. The default folder is `ConX:` or
  `ConX:\Games`. Omni360 does not distribute, install, patch or load the
  proprietary module, and does not write flash, NAND or `launch.ini`.
- Put your own extracted disc folders on that share, for example
  `ConX:\Games\Example\default.xex`. ISO files, GOD/STFS packages and original
  Xbox executables are not handled by this provider.
- Settings > Plugins > Network games (ConnectX): Install from source (stays
  off), Enable, then configure:
  - **Server**: private IPv4 or PC host name (for example `ErrorPC`).
  - **Share**: one share name (for example `XboxGames`).
  - **Folder**: `ConX:` or `ConX:\Games`.
  - **Username**: share user name (for example `xbox`); saved in `settings.txt`.
  - **Password**: session memory only; never written to `settings.txt` or logs.
  - **Connect**: calls the marked native seam. It does not guess XDK APIs.
- The share settings are saved in `settings.txt` as `connectx-server:`,
  `connectx-share:`, `connectx-user:` and `connectx-library:`. A cached
  background probe reports whether `ConX:` is readable; a reachable mount
  triggers a library rescan. Choose a game in the normal library; the host
  validates the folder, verifies its `default.xex` and launches via `ConX:`.
- Native mounting is **not implemented**. `plugins/connectx/ConnectXMount.h`
  is the single seam (`ConnectXConnect` / `ConnectXDisconnect`) and
  `OMNI_CONNECTX_NATIVE_MOUNT_VERIFIED` is 0. The Connect button currently
  shows that native mounting is unavailable and asks you to use an existing
  mount. The questions needed to implement it are in
  [XDK-QUESTIONS.md](XDK-QUESTIONS.md).
- ConnectX often depends on obsolete SMB1. Do not expose SMB to the internet,
  or weaken the security of a general-purpose PC just to test this. Use an
  isolated, private, restricted read-only test share if a compatible setup
  already exists.
- The adapter and seam are tested on the host, but actual mounting, game
  launch, streaming performance and disconnect behavior still need a real
  Xbox and compatible driver. A slow SMB call during a scan or launch may
  still block; the mount probe is independent of the dashboard draw loop.

## NetISO (existing manager/ISO launcher)

- Use the existing NetISO Manager and compatible console driver; the PC
  helper is under plugins/netiso/pc. Follow its README and the existing
  docs/dev/BADAVATAR-NETISO.md before testing. Do not modify the console's
  boot configuration just to try this dashboard.
- The existing `Hdd1:\NetISO` layout uses one folder per title, containing
  `netiso.cfg` and `default.xex`. The dashboard scans valid direct tiles only.
- Settings > Plugins > Network games (NetISO): Install from source (stays
  off), Enable and configure the PC's private IPv4 address, or leave it blank
  to preserve the unconfigured launcher behavior. The port 4323 check only
  indicates TCP reachability, not a successful mount or verified game
  compatibility.
- Changing the server ignores delayed replies for the previous address.
  Offline status is displayed dynamically rather than saved in game names.
  Both network providers are kept out of local storage/removal accounting,
  and a local duplicate keeps priority over a remote copy.

## Host tests

From the repo root, build each launch SDK test using g++ or MSVC in C++03
mode with warnings enabled and run the executable:

- `plugins/tests/launch_provider_test.cpp`
- `plugins/tests/plugin_host_test.cpp`
- `plugins/tests/plugin_installer_test.cpp`
- `plugins/tests/community_catalog_test.cpp` (also link `src/cJSON.c`)
- `plugins/tests/connectx_provider_test.cpp`
- `plugins/tests/connectx_config_test.cpp`
- `plugins/tests/profile_look_test.cpp`

All seven passed on 2026-12-24 with MSVC 19.44 (`cl`), including the
published community catalog. The NetISO PC bridge's Python tests are separate.
These are not console tests.

## Before a release

Build with the authorized Windows Xbox 360 XDK, in a separate test folder.
Verify both providers independently and together, toggle persistence,
scan, valid and invalid games, no-driver and server-off behavior, recovery
after reconnect, local duplicate preference, storage exclusion, ConnectX
settings persistence and the honest "native mount unavailable" message, and
no automatic modification of `launch.ini` or NAND. Test on the user's actual
softmod before declaring compatibility. The prior downloadable preview does
not contain these changes.

See [catalog v1](../../plugins/catalog/README.md) for source links and the
catalog format.

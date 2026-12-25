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
  - **Password**: session memory only; never written to `settings.txt`,
    any credential file or logs. Setting it empty, Clear, Disable, Remove or
    closing Omni wipes it.
  - **Clear**: wipes the session password and removes the saved username.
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

### Network library locations (pass 18)

An existing `ConX:` mount can be used without enabling the ConnectX plugin.
Settings → Library → **Network locations** adds one or more paths (`ConX:` or
`ConX:\Games`), each saved as a `network-games-path: <path>` line in
`settings.txt` (with `|depth` only when it is not the default 3). The row lists
**Rescan**, **Edit** and **Remove**, and shows **Connected**, **share not
connected**, or, when no host has mounted the drive,
`no ConX: drive: a ConnectX host (Aurora/FSD plugin, or the Omni host once built) must be running`.

Each location is scanned for extracted game folders with `default.xex` up to
the selected depth; several games per share and nested folders work, and a
rescan removes games that are gone. Metadata comes from the same
`GodReadExecutableFile` path as local folder games, so titles and artwork
match. A folder with no readable `default.xex` (for example half copied) is not
listed. Network entries use the normal library list, sort, filter, search,
detail page and launch; they carry the `(ConnectX)` tag. A local copy wins
when the same game is in both places. Their library records keep the network
folder path so cache-backed relaunches do not rescan from scratch, and a new
or removed location changes the cache key.

Launch verifies the share/folder live, runs the recorded folder's
`default.xex`, and returns to the dashboard with a plain message
(`share not connected`, or that `default.xex` is missing) if the share or file
is gone. It never mounts, remounts, disconnects or otherwise changes a mount
Omni did not create. Missing network locations are skipped during scanning and
do not stop local folders or NetISO.

The model, detector and scanner are in
`plugins/connectx/NetworkLibrary.h`, with host tests in
`plugins/tests/network_library_test.cpp`. Native SMB mounting remains blocked
as below; PC host tests do not prove SMB reads or launch on a console.

### Native mount blocker (pass 16/17 evidence)

The installed ConnectX module exposes 24 exports only (`CxGetVersion`,
`NbtNetbios`, 22 `Smb*`, `SmbStartup` ordinal 23, `SmbWriteFile` ordinal 24).
`SmbStartup` takes no arguments and only starts the redirector. The connection
path is internal (`RdrWNetAddConnection3W`), and authentication uses host
callback tables passed through `NbtNetbios` opcode 1; their ABI is undocumented
and the FSD/Aurora host glue is not released. Config comes from the NAND-backed
`XCONFIG_USER_SMB_CONFIG` setting with no password field. An ordinary title
cannot load or configure the module (`XexLoadImage` from a title thread returns
`0xC0000022`). The module speaks SMB1 only. Omni360 therefore fails closed with
the explicit reason and never claims a mount.

### Windows 11 shared folder (minimum compatible configuration)

ConnectX needs SMB1. Windows 11 uses SMB2/3 by default, so these steps enable
SMB1 only for an isolated private test LAN. Do not expose SMB to the internet.
Use an account with a non-empty password; guest and blank-password logons are
blocked by Windows 11 by default.

1. Create a dedicated local Windows account for the console (for example
   `xboxshare`) with a non-empty password.
2. Create a folder such as `D:\XboxShare` and put extracted game folders in it
   (for example `Example\default.xex`). Right-click → Properties → Sharing →
   Advanced Sharing → Share this folder. Give it a share name with letters,
   digits, spaces, dot, underscore or hyphen (no `\ / : * ? " < > |`, no
   trailing dot or space). Grant `xboxshare` Read (Change only if saves must
   write). Check the folder's Security tab also grants that account.
3. Set the network profile to **Private**. Allow **File and Printer Sharing**
   in Windows Firewall for the Private profile, or add an inbound TCP 445 rule
   limited to the Xbox's LAN address.
4. Enable optional feature **SMB 1.0/CIFS File Sharing Support** (Settings →
   System → Optional features → More Windows features; or as administrator:
   `Enable-WindowsOptionalFeature -Online -FeatureName SMB1Protocol -All`).
   Restart if Windows asks. Only the SMB1 server is needed by the console.
5. Note the PC IPv4 address with `ipconfig` (private `192.168.x.x`,
   `10.x.x.x` or `172.16-31.x.x`). A PC name must be 15 characters or fewer.
   Optional PC check: `Test-NetConnection <PC-IP> -Port 445` succeeds.
6. In Omni: enable ConnectX, enter Server, Share, Folder, Username and
   Password, then Connect. Connect reports the explicit native-mount blocker
   message; `ConX:` does not appear in this build.
7. After testing, disable SMB1 with
   `Disable-WindowsOptionalFeature -Online -FeatureName SMB1Protocol` unless
   you need it, and remove the test share or account.

Limitations: SMB2/SMB3 are not supported by the Xbox 360 ConnectX redirector.
Do not also disable firewalls, SMB signing or other protections. Windows 11
compatibility remains unverified until a native mount path exists and is
tested on the console.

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
- NetISO credentials: the PC bridge's optional Xbox FTP password and its
  server session have their own handling under `plugins/netiso/pc`; Omni360
  has no NetISO credential setting in `settings.txt` or any credential file.

## Host tests

From the repo root, build each C++03 host test using g++ or MSVC with warnings
enabled and run the executable:

- `plugins/tests/launch_provider_test.cpp`
- `plugins/tests/plugin_host_test.cpp`
- `plugins/tests/plugin_installer_test.cpp`
- `plugins/tests/community_catalog_test.cpp` (also link `src/cJSON.c`)
- `plugins/tests/connectx_provider_test.cpp`
- `plugins/tests/connectx_config_test.cpp`
- `plugins/tests/connectx_connection_test.cpp`
- `plugins/tests/profile_look_test.cpp`

Pass 16/17 note: `plugins/tests/catalog_contract_test.py` was removed by
upstream fork commit `f1850d8` together with the bundled `catalog.json`, so no
bundled catalog remains to check. `community_catalog_test.cpp` covers catalog
parsing and installation state. Run the NetISO PC self-test
(`python plugins/netiso/pc/OmniNetISO.py --self-test`) separately. These are
not console tests.

## Before a release

Build with the authorized Windows Xbox 360 XDK, in a separate test folder.
Verify both providers independently and together, toggle persistence, source
retry after a failed fetch, scan, valid and invalid games, no-driver and
server-off behavior, recovery after reconnect, local duplicate preference,
storage exclusion, ConnectX session password clearing and the honest
"native mount unavailable" message, and no automatic modification of
`launch.ini` or NAND. Test on the user's actual softmod before declaring
compatibility. The prior downloadable preview does not contain these changes.

See [catalog v1](../../plugins/catalog/README.md) for source links and the
catalog format.

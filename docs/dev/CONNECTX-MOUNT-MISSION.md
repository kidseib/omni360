# Native ConnectX mounting — Windows/XDK integration mission

## Pass 20 status: boot-safe host rebuild and `Hdd:` plugin path

The first host build black-screened at boot on Josh's console. The host entry (`DllMain`)
now only inits the channel, writes one line to `Hdd1:\OmniConnectXHost.log` and returns;
the worker thread and `connectx.xex` load start only when Omni calls export 1
(`OmniCxGetChannel`). Channel layout, export 1 and result codes are unchanged, so Omni has
no code change and the version stays `0.44.0-plugin-preview.8`. New host XEX (kit only):
32768 bytes, SHA256 `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134`.
The `launch.ini` plugin line must be `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`:
DashLaunch skips a `Hdd1:` plugin line silently. `launch.ini` must be plain ASCII, and a
`launch.ini` at the root of a FAT32 USB stick is read first and is the boot recovery path;
a `.bak` file is never read. File paths read by our own code keep `Hdd1:`.

## Pass 19 status: boot host path implemented (not hardware-tested)

The specialist finished `OmniConnectXHost.xex` (source and docs in
`native/omni-connectx-host/`; built XEX in the Desktop preview kit only). It loads the
user's ConnectX module from its own INI, calls `SmbStartup` (ordinal 23), writes the
module's SMB config, creates `\??\ConnX:` and verifies `ConnX:\Xbox360\System`. Omni's
`plugins/connectx/ConnectXHostClient.h/.cpp` finds the host with
`XexGetModuleHandle("OmniConnectXHost.xex")` + export ordinal 1, validates host limits,
sends Connect/Disconnect over the UTF-16LE channel and polls with a 15 s timeout. Success
is reported only when the host says mounted + OK (Connect) or idle + OK (Disconnect).

Credentials: the password is only in session memory and the channel message; the host
temporarily writes the module's one SMB config field (category 3 / index 0x10) because the
module has no other credential input, and restores the saved bytes on Disconnect. A crash or
power loss while connected can leave it there until the next Connect and Disconnect. The docs
in `native/omni-connectx-host/INSTALL.md`, `docs/dev/CONNECTX-NETISO.md` and
`docs/dev/TEST-ON-XBOX.md` state this plainly and give the no-password Guest share route.
The boot-to-game path is still unproven on Xbox hardware. The older notes below are kept
for history.

Hardware feedback: the user installed/enabled ConnectX and selected Folder. Omni only asks for an already-mounted ConX: path. This is **not** a complete ConnectX integration. The desired workflow is to enter the SMB server, share, username and password inside Omni, explicitly connect, scan and launch games, without launching Aurora first.

## Verify the actual module interface before changing native code

The build PC has an authorized VS2010/XDK environment. Inspect its locally installed headers, samples, import libraries and locally authorized compatible ConnectX module for the supported startup / mount interface. Record version, verified declarations, calling conventions, return values, required module lifetime, how ConX: is created and how it remains accessible in a launched game. Do not publish proprietary headers, binary modules, credentials or private paths.

Public reference https://github.com/emoose/xbox-reversing/blob/master/x360_imports.py lists ConnectX export 0x17 as SmbStartup, but **does not specify the prototype or mounting contract**. An ordinal alone is insufficient. Do not guess a function-pointer signature or patch kernel addresses. The historical instructions at https://consolemods.org/wiki/Xbox_360:ConnectX confirm an external compatible patched module is necessary; no missing driver is distributed by Omni.

If the declarations or supported mounting contract cannot be verified, report the missing evidence and stop instead of shipping a fake Connect button. User can supply access to a legally obtained module as needed.

## Implementation once verified

- Settings > Plugins > ConnectX: Server (private LAN host/IP), Share, Username, Password (masked, never log), Connect, Disconnect where supported, connection status and game folder. Install/enable alone never loads or mounts anything. Keep NetISO independent.
- Use the verified API only, invoking a user-supplied compatible module explicitly; no blind probing of executable exports, no firmware, NAND, launch.ini, DashLaunch slot, Aurora, or existing driver changes. Do not replace an existing mount. If a module is unavailable or incompatible, show actionable detail. Do not distribute the module.
- Perform connection/probe on a worker; discard stale results, never block the UI. Only report success after the requested share is genuinely readable as ConX:. Preserve existing adapter for users with an already mounted share. Respect plugin disable and remove; do not tear down a mount owned by another app.
- Keep credentials out of settings.txt, logs, source code, FTP-accessible storage and build artifacts; prompt each session unless there is a reviewed secure storage mechanism. Never accept arbitrary module paths or download binaries from catalog sources.
- Existing code: src/main.cpp ConfigureNetworkProvider, src/Launch.cpp ConnectXProbeWorker/ConfigureConnectXProbe, plugins/connectx/ConnectXLaunchProvider.h. Keep all network path/local-storage guards.
- SMB1 is obsolete; use an isolated private read-only test share. Do not weaken a general-purpose PC or expose SMB to the Internet.

## Gates

Run all six C++03 host tests and add tests for connection input validation, disabled/absent-module behavior, pending/stale worker results, credential handling and error reporting. Rebuild with actual XDK, only after verified native implementation; increment preview version, provide BUILD-INFO.txt. Real Xbox tests: no module, bad credentials, connection to private test share, scan and launch owned extracted game, disconnect/reconnect, local games still launch, no changes to launch.ini or existing drivers. User uses a softmod; module compatibility and title-transition behavior are unverified. Do not call a build hardware-tested until Josh confirms.

## Windows build PC investigation (reported by Freebuff, 2026-12-24)

Local commit `eba059a` was not pushed (403). The following findings were supplied by Josh from Freebuff's build session; this entry records them without claiming to reproduce the local commit or independently inspect the XDK binary.

- The installed XDK contains the official `connectx.xex` and export ordinal 0x17, `SmbStartup`.
- Freebuff reports that the routine starts the redirector and does not take server, share or username parameters; no matching header or documented mount/configuration interface was found locally. This is not a verified invocation contract.
- No compatible patched community ConnectX module was found on the build PC. Freebuff reports that Aurora's implementation uses configuration files on console flash, which is outside the project's no-NAND-write requirement.
- The missing information is the supported way to supply share connection parameters without flash changes and preserve the mount through title transitions. A legally available compatible module and a verified interface are required for the existing-driver integration route.
- No new XEX was produced. Existing ConX scanning, NetISO, launch.ini and drivers remain unchanged. Keep the current adapter and fail closed; do not ship a placeholder Connect button or guess driver calls.

If no safe supported interface exists, investigate a separately scoped open-source network filesystem/redirector approach or reuse a verified existing mounted share. A user-mode SMB browser alone cannot promise direct game execution after the dashboard exits. Treat any new driver or different game transport as a separate design and hardware validation effort.

## Priority and next investigation (Josh)

ConnectX is the priority. NetISO remains separate and unchanged; do not substitute an ISO server or an SMB-to-ISO bridge for direct extracted-folder SMB launch. Focus next on obtaining a legally accessible compatible patched module already owned by the user (read-only copy from their existing Aurora plugin directory, if present), or its authorized original and compatible patch, without executing or modifying anything on the console. Inspect the module/configuration interface on the build PC to establish its expected configuration source, exact version, lifetime and whether a supported HDD or in-memory configuration method exists. Do not publish the binaries or patch, read/share actual SMB passwords, write flash, hook unknown kernel addresses, or assume the stock XDK module alone can mount the share. Report evidence, not conjecture. A verified existing module and documented no-flash setup is the fastest path; if unavailable, scope a separate open-source SMB redirector capable of surviving title transitions. An SMB reader alone is not sufficient.

## Verification result (pass 12, 2026-12-24)

No native mount integration was added and no new XEX was built. The
interface could not be verified on the build PC.

Found: the authorized Xbox 360 XDK (2.0.21256.3) includes an official
PowerPC copy of the Microsoft Xenon Network Redirector module
(`connectx.xex`, internal exports named `CxGetVersion`, `NbtNetbios` and
22 `Smb*` calls including `SmbStartup` at ordinal 0x17). The XDK has no
header, import library, sample or document that declares this interface.
Inspection shows `SmbStartup` takes no server, share, user or password
arguments, only starts the redirector and returns a status. No export
accepts connection settings.

Missing:
- A compatible patched ConnectX module is not present on the build PC.
- No verified declaration or configuration contract for server, share,
  username and password. Public reports say Aurora/FSD store them in
  console flash files; that format is undocumented and writing flash
  would change NAND.
- No verified way for an ordinary title to load the module, or to create
  `ConX:` and keep it mounted for a launched game, without a plugin
  loader, a `launch.ini` entry or a mount owned by another app.

Omni does not show a Connect button or guess an export prototype from
this evidence. To proceed, supply a legally obtained compatible module
and its written interface or configuration contract: how server, share
and credentials are passed, how `ConX:` is created and kept alive across
a title launch, and confirmation that an ordinary title may load it
without NAND, `launch.ini` or existing driver changes.

### Additional material checked (pass 13, 2026-12-24)

Two community FreeStyle Dash 2.2 / ConnectX archives were inspected.
`connectxplugin.zip` holds a prebuilt 79,872-byte PowerPC `connectx.xex`
(SHA-256 `7cace98c5a74891f78d2d6dd3b04d071c4d2c9f06dd6d8c796bfd9887a86f67b`,
the published pre-patched copy). `connectxpatch.zip` holds
`connectx_patch.xexp` and a `ReadMe.txt`. The ReadMe says the module is a
FreeStyle Dash 2.2 plugin: patch a devkit `connectx.xex` v2.0.20353.0 with
`xextool`, put it in the FSD plugins folder, enter share, username and
password in the FSD plugin settings, and cold reboot before `ConX:`
appears. The archives contain no source code, header, import library,
prototype or documented configuration format, and no PC tool. They do not
show how an ordinary dashboard title can pass server, share or credentials,
or load the module without an FSD plugin loader, a reboot and console
flash state. The XDK 2.0.21256.3 module from pass 12 is a different version
from the v2.0.20353.0 base this patch targets. The missing evidence above
is unchanged, so no mount UI or build was added.

### Pass 14 module analysis (2026-12-24)

Branch basis: local master at `cad8fea`; `origin/master` is `f09ec1c` (newer
than `a0136f5`). No source, UI or build change was made. The supplied
`connectx.xex` and `connectx_patch.xexp` were decoded without running them
on the console.

Patch diff, at byte level: the xexp contains one delta record. It changes
only 14 literal bytes in the image (RVA `0x1e830`, length `0x7fe0`), all in
the immediate byte of `li r3, 2` instructions in the module's `NetDll_*`
wrapper functions (XNetStartup `0x23784`, XNetRandom `0x23798`,
XNetGetTitleXnAddr `0x237a0`, XnpGetConfigStatus `0x237b0`, and the
WSAStartupEx/socket/closesocket/setsockopt/getsockname/bind/connect/listen/
accept/select/recvfrom/sendto wrappers at `0x2634c`-`0x267c8`). Two further
8-byte wrapper bodies at `0x237a0`/`0x237b0` are produced by output
back-references to the same `li r3, 2` pattern. This changes the first
`caller` argument passed to XAM from `XNCALLER_TITLE` (1) to
`XNCALLER_SYSAPP` (2). The patch adds no code, string, import, export,
config read or credential store. The module imports 62 xboxkrnl and 18 xam
functions; exports 24 functions by ordinal (`CxGetVersion` 0x4000,
`NbtNetbios` 0x40f0, 22 `Smb*`, `SmbStartup` ordinal 23 at 0x42d0,
`SmbWriteFile` ordinal 24 at 0x4330).

Configuration source found: the SMB session-setup code at `0x16008` calls
`ExGetXConfigSetting(category=3, setting=0x10, buf, 0x100, NULL)`, which
is the documented Xbox 360 `XCONFIG_USER_CATEGORY` /
`XCONFIG_USER_SMB_CONFIG` 256-byte setting. It splits the ASCII string at
the first two tab characters and converts the three fields with
`MultiByteToWideChar` into the session structure: field 1 to offset
`+0x204` (max 0x100 wide chars, default `Xenon`), field 2 to offset `+2`
(max 0x100 wide chars, default `Default0000`), field 3 to offset `+0x406`
(max 0x0F wide chars, default empty). No password field, password string,
password hash or exported setter appears in the module. Authentication
calls through a host-provided pointer at BSS RVA `0x289d4` (with the
`Negotiate` package name and the session strings); that pointer is not set
by code in the module. `SmbStartup()` takes no arguments and calls the
module's subsystem init (`0x13310`); the object-namespace setup
(`\Network`, `\Network\Smb`, `\Network\RealSmb`, etc.) is done by
`0x4338`, which is reached from `NbtNetbios` opcode 1 and uses two host
tables passed in r5/r7 and stored at BSS `0x2879c`/`0x287a0`. The module
does not create those tables itself.

Missing evidence, still blocking a real standalone mount:

- The password path and the complete XConfig `SMBConfig` format used by
  FSD/Aurora: the module parses only three fields and has no password
  setter; Aurora/FSD host glue is required and is not in the archives.
- The host callback contract for `NbtNetbios` opcode 1 (the r5/r7 table
  layouts at `0x2879c`/`0x287a0`) needed to initialize the redirector and
  create the `\Network\Smb` object namespace that exposes `ConX:`. This
  ABI is undocumented and is not self-contained in the module.
- XConfig (category 3, setting 0x10) is flash/NAND-backed console config;
  the only public setter is `ExSetXConfigSetting`, which writes NAND and is
  forbidden by this project's constraints. No verified in-memory or
  HDD-only override contract exists without hooking kernel internals.
- A legally obtained unpatched devkit `connectx.xex` v2.0.20353.0 is
  still needed to regenerate and verify the patch base; only the
  community pre-patched copy was supplied. An ordinary title cannot load
  and mount this module by calling `SmbStartup` alone; `SmbStartup` returns
  `0x80004005` until the redirector is initialized through the FSD/Aurora
  host path. No fake Connect UI was added and no XEX was built.


## Pass 16 delivery: in-Omni ConnectX feature and remaining blocker (2026-12-24)

Implemented in source (`master`, preview.5):

- `plugins/connectx/ConnectXConnection.h`: shared C++03 validation,
  normalisation (`DESKTOP-PC` upper-case, private IPv4), `\\SERVER\Share`
  UNC helper, password masking, error text and a generation-checked state
  machine (Disconnected/Connecting/Connected/Error, stale results ignored,
  disconnect/cancel).
- `src/Launch.cpp/.h`: ConnectX connection worker integrated with the existing
  probe; TCP 445 reachability test and ConX: readability check; stale result
  protection; Disconnect resets state only and never unmounts a mount owned
  by another app. The password is not passed to the worker or kept.
- `src/main.cpp`: Settings > Plugins > ConnectX connection section with PC
  address, share name, username, masked password, Edit/Clear credentials,
  Connect, Test, Disconnect, status and Details. Server/share/username persist
  in `settings.txt` under `connectx-server: `, `connectx-share: `,
  `connectx-username: `. The pass 16 XOR password file
  `game:\connectx.cred` was REMOVED in pass 17 (readable over FTP and unused
  after the origin merge). Password is session memory only: Set, Connect,
  Disable, Remove, Clear and closing Omni wipe it; never in settings.txt, a
  credential file or logs. Existing ConX: Folder scan adapter and NetISO are
  unchanged; plugins stay disabled by default.
- `plugins/tests/connectx_connection_test.cpp`: validation, masking, UNC,
  state, stale results, disconnect and error-text tests. All seven host C++
  tests, the Python catalog test, NetISO PC self-test and doc link check pass.
- Windows 11 sharing guide and physical Xbox test procedure added to
  `docs/dev/CONNECTX-NETISO.md` and `docs/dev/TEST-ON-XBOX.md`.

Connect/Test fail closed: if the PC answers on TCP 445 but `ConX:` is not
readable, Connect sets Error with the exact missing-API message and does not
report success. The actual mount remains blocked by the following evidence,
verified against the installed official XDK 2.0.21256.3 module/PDB and the
supplied community module:

1. Official module exports (24): `CxGetVersion` 0x3000, `NbtNetbios` 0x30f0,
   22 `Smb*`, `SmbStartup` ordinal 23 at 0x32d0, `SmbWriteFile` 0x3330.
   `SmbStartup` takes no arguments, calls `SmbpStartup` 0x12688 and returns
   E_FAIL if the redirector init chain fails. No exported call takes server,
   share, username or password.
2. Connection path is internal: `RdrWNetAddConnection3W` 0xedf0 (not
   exported) stores password at connection+0x38, username at +0xc and calls
   `SessionConnect` 0x8710. `SessionConnect` calls `[0x980277c0]+0x20`, a
   host callback installed via `NbtNetbios` opcode 1 (stores r5/r7 into
   `.data` 0x980277bc/0x980277c0). The table layout and callback ABI are not
   documented and no host glue is present in the module or public FSD source
   (FSD's ConnectX glue is not released).
3. Configuration is read at 0x154f8 via `ExGetXConfigSetting(3, 0x10, ...)`
   (`XCONFIG_USER_SMB_CONFIG`, 256-byte tab-separated ASCII; only three
   fields, defaults Xenon / Default0000 / empty; no password field). It is
   NAND/flash-backed; `ExSetXConfigSetting` writes NAND and is forbidden.
4. `g_pfnAcquireCredentialsHandle` 0x279f4 and
   `g_pfnInitializeSecurityContext` 0x27a00 exist in `.data`; `xam.xex`
   exports are resolved via `XexGetProcedureAddress` stub 0x25b08. The
   credential/host authentication path remains undocumented.
5. The supplied `connectx.xex` (v2.0.20353.0, 79,872 bytes, sha256
   7cace98c5a74891f78d2d6dd3b04d071c4d2c9f06dd6d8c796bfd9887a86f67b) is
   pre-patched with 14 bytes (`li r3,2` caller TITLE->SYSAPP); it adds no
   config or credential code. It cannot be placed in the repository (XDK /
   proprietary module binaries forbidden), and the unpatched base is not
   supplied. Title-level loading of this NAND system component is unverified.
6. Windows 11 uses SMB2/3 by default; the Xbox 360 redirector is SMB1-only
   (NT LM 0.12). Enabling SMB1 is required, is insecure outside a private test
   LAN, and is documented as such; SMB2/SMB3 compatibility is not claimed.

A real native mount still needs a documented, non-NAND credential/config and
initialization contract (the host callback table ABI and auth path) or an
approved different design. No unverified prototype, address hook or fake
mount was added.


## Pass 17 merge and fixes (2026-12-24)

- Merged `origin/master` `f1850d8` (Josh's preview.5 plugin work: source-only
  catalog, removed bundled plugins/catalog, ConnectXConfig/ConnectXMount seam,
  session-only password) and upstream `JustGillin/omni360` master `24ebe22`
  (`0.44.0-beta`) into `master`. Version is `0.44.0-plugin-preview.6`.
- Conflict resolution kept Josh's ConnectX settings UI/config seam where both
  lines did the same thing; pass 16 new files `plugins/connectx/ConnectXConnection.h`,
  `plugins/tests/connectx_connection_test.cpp` and the Launch.cpp worker/model
  remain. Clear action wipes the session password and removes saved username.
- Removed every trace of `game:\connectx.cred` and XOR storage from source and
  docs. NetISO has no Omni credential file or settings key; the NetISO PC
  bridge keeps its own separate server-side handling.
- Reopening Settings now retries failed (`SOURCE_ERROR`) community sources as
  well as idle ones (`SOURCE_IDLE`), but never a source already fetching.
- Native mount remains blocked: an ordinary title cannot load the module
  (`XexLoadImage` from a title thread returns `0xC0000022`); auth needs
  unreleased host callback glue; config is NAND-backed and SMB1-only. Connect
  keeps failing with the explicit reason.

## Pass 18 network library locations (2026-12-24)

- Added `plugins/connectx/NetworkLibrary.h`: network library location model
  (`ConX:` / `ConX:\Games`), `network-games-path:` settings persistence with a
  clear network flag, availability classification with plain words
  (`share not connected`, no-`ConX:` host detector message), and an
  extracted-game scanner using the same metadata callback shape as local
  folder games. Version is `0.44.0-plugin-preview.7`.
- Settings → Library lists network locations with Rescan, Edit and Remove,
  shows availability in each row, and shows the plain host message when no
  `ConX:` drive exists. The ConnectX plugin row also shows that detector when
  no host is mounted.
- Scanned network games become ordinary library entries (`InstalledGame.folder`
  with the recorded `ConX:` folder path), carrying the existing `(ConnectX)`
  tag, merged with local games so a local copy is preferred. ConnectX network
  locations scan and launch even with the plugin switch off; NetISO stays
  independent.
- Launch uses the recorded folder's `default.xex`, checks live availability
  and returns to the dashboard with a plain message when the share or file is
  missing. It never creates or changes a mount.
- New host test `plugins/tests/network_library_test.cpp` covers add, persist,
  duplicate, remove, unavailable share/no host reasons, scanner valid/nested/
  several/missing default.xex/half-copied/unreadable root/rescan, merge/tag/
  search/detail/launch-path expectations. Existing host tests stay green.
- Native SMB mount remains blocked (same evidence as passes 16/17). The host
  tests do not prove real `ConX:` reads, streaming, artwork loading or launch
  on a console; Josh's checklist is in `TEST-ON-XBOX.md` and the preview.7 kit.

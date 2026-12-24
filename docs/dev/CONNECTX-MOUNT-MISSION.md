# Native ConnectX mounting — Windows/XDK integration mission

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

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

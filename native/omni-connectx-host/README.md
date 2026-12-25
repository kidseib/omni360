# OmniConnectXHost.xex

Boot component (DashLaunch plugin) that brings up ConnectX for Omni360 without Aurora.
Built with VS2010 + Xbox 360 XDK 2.0.21256.3. This folder holds source and docs only; the
built `OmniConnectXHost.xex` is shipped in the Desktop preview kit, not in git. See
`INSTALL.md` and `TEST-ON-XBOX.md` in this folder.

Current build (pass 20, boot-safe entry): 32768 bytes, SHA256
`cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134` (0 warnings, 0 errors).
The channel layout, export 1 and the result codes are unchanged from the first build, so
the Omni360 side needs no change.

## Files
- `OmniConnectXHost.cpp` - host source (safe entry, log, lazy worker, module load, config,
  SmbStartup, link, probe, channel thread)
- `OmniCxChannel.h` - channel layout + result codes (shared contract with Omni; unchanged)
- `OmniConnectXHost.def` - export `OmniCxGetChannel @1`
- `OmniConnectXHost.vcxproj`, `xex.xml`, `build.ps1` - VS2010 / XDK project and build script
- `INSTALL.md` - console install, exact `Hdd1:\OmniConnectXHost.ini`, the `launch.ini`
  `Hdd:` plugin line, ASCII and USB recovery notes, and one-step rollback
- `TEST-ON-XBOX.md` - ordered physical Xbox test list (boot test first)
- `HOST-DESIGN.md` - host design notes and credential policy

Build output (`Build/`) is ignored and not in git. Build with `build.ps1` (VS2010 + XDK) or
copy the built XEX from the Desktop preview kit.

## Boot-safety rule (pass 20)
`DllMain` runs inside DashLaunch's boot-time plugin load. It must do a minimal init and
return: zero the channel page, set version/state/result, write one bounded log line,
`return TRUE`. No thread, no INI read, no `XexLoadImage`, no `SmbStartup`, no config write,
no link, no loop, no wait. The worker thread is started only when Omni calls export 1
(`OmniCxGetChannel()`); all file work, the `connectx.xex` load and every request run on that
worker after that call.

## Log
`Hdd1:\OmniConnectXHost.log` (`\Device\Harddisk0\Partition1\OmniConnectXHost.log`).
One line per step, ASCII, `[ticks] text`, opened/written/closed per line (flushed). Size
capped at 0x8000 bytes (rolled over when full). No usernames, passwords, computer names or
share names. Steps logged: `entry reached ...`; `Omni called OmniCxGetChannel; starting
worker thread`; `worker thread started ...`; `INI found: ...` / `INI not found...`;
`module path: ...`; `module load ok...` / `module load FAILED ntstatus=0x...`;
`request op=N start`; `request op=N done state=S res=0x........ detail=0x........`.

## Host INI (`Hdd1:\OmniConnectXHost.ini`, optional)
```
[OmniConnectX]
Module=Hdd1:\Plugins\connectx.xex
```
Search order: `\Device\Harddisk0\Partition1\OmniConnectXHost.ini`,
`\Device\Harddisk0\Partition1\Omni\OmniConnectXHost.ini`, `Hdd1:\...`, the same two on
`Usb0:` and the root of `\Device\Mass1`/`Usb1:`. Default `Module` is
`\Device\Harddisk0\Partition1\Plugins\connectx.xex`. Paths may use `Hdd1:\`,
`Usb0:\`..`Usb3:\`, a device path, or a name relative to the INI folder. The INI holds no
credentials and is read by the worker (after Omni calls the channel), not at boot.

## DashLaunch plugin line (read this)
DashLaunch recognises `Hdd:` and `Usb0:`, not `Hdd1:`. The `launch.ini` line must be:

```ini
plugin3 = Hdd:\Plugins\OmniConnectXHost.xex
```

A line with `Hdd1:\Plugins\OmniConnectXHost.xex` is skipped silently by DashLaunch.
`launch.ini` must be plain ASCII text; a UTF-16 file is rejected by DashLaunch. A
`launch.ini` at the root of a FAT32 USB stick is read before the HDD one, and it is the
recovery path when a plugin line stops the boot. A `.bak` file is never read by DashLaunch.
See `INSTALL.md` section 3.

## Channel (for the Omni side — protocol unchanged)
The XDK has no `CreateFileMapping` and the 360 kernel exports no named sections, so the
channel is one page (`OmniCxChannel`, 0x1000 bytes) inside the host module, reached through
export 1:

```c
HANDLE h; void *(*getChannel)(void); OmniCxChannel *ch;
XexGetModuleHandle("OmniConnectXHost.xex", &h);
XexGetProcedureAddress(h, 1, &getChannel);
ch = getChannel();   /* first call starts the host worker thread (not at boot) */
```
(Same method Omni already uses for `launch.xex` exports in `src/Launch.cpp`.)

After the first `getChannel()` call the channel is briefly `state == OCX_STARTING (1)` while
the worker reads the INI and loads the module; poll a STATUS op or wait until it settles to
`OCX_IDLE (0)` + `Ready. ConnectX module loaded`, or `OCX_FAILED (3)` + `0x8001`.

Request/response (serialised, one at a time):
1. Write `server`/`share`/`user` and the UTF-16LE password into `pass` (as `uint16_t*`;
   `passLen` is in UTF-16 code units, max 14), set the length fields, clear `status[0]`,
   write `reqOp`, then increment `reqSeq`.
2. Wait until `rspSeq == reqSeq` (poll with `Sleep(10)`, timeout 15000 ms). Read `state`,
   `lastResult`, `lastDetail`, `status` (UTF-16LE plain words).
3. The host zero-fills `pass`/`passLen` after every operation. The Omni side should zero its
   own copy too. Never put the password in a file.

Ops: `OCX_OP_CONNECT` (1), `OCX_OP_DISCONNECT` (2), `OCX_OP_STATUS` (3), `OCX_OP_RESTORE` (4,
same as disconnect). States: `OCX_IDLE` 0, `OCX_STARTING` 1, `OCX_MOUNTED` 2, `OCX_FAILED` 3.
Results: `OCX_OK` 0, `OCX_ERR_NO_MODULE` 0x8001, `OCX_ERR_STARTUP` 0x8002, `OCX_ERR_CONFIG`
0x8003, `OCX_ERR_LINK` 0x8004, `OCX_ERR_UNREACHABLE` 0x8005, `OCX_ERR_BAD_REQUEST` 0x8007,
`OCX_ERR_AUTH` 0x8009, `OCX_ERR_NOT_FOUND` 0x800A, `OCX_ERR_ACCESS` 0x800B.
`lastDetail` carries the raw failing code (module load NTSTATUS, `SmbStartup` HRESULT, or the
Win32 error / NTSTATUS from the `ConnX:` probe).

Request limits: server 1..15 chars (host uppercases a-z, no `\` or `/`), share 1..127 chars,
user 0..63 chars, pass 0..14 chars; printable ASCII only, no TAB.

## What the host does
- Boot (`DllMain`): channel init + one log line only (see boot-safety rule).
- On the first channel call (export 1): start the worker; the worker reads the INI, loads
  `connectx.xex` and resolves ordinal 23 (`SmbStartup`).
- Connect: validate fields, verify module, save the current category 3 / index 0x10 setting
  (0x100 bytes) in RAM, write `"<Computer>\<Share>\t<Username>\t<Password>\t"` (ANSI, trailing
  TAB) with `ExSetXConfigSetting(3, 0x10, buf, 0x100)`, call `SmbStartup`, create
  `\??\ConnX:` -> `\Network\Smb` only if the name is free, then verify
  `\??\ConnX:\Xbox360\System` opens (fallback: the share root `\??\ConnX:\*`). On any failure it
  deletes its own link, restores the saved config and reports the mapped reason.
- Disconnect: delete only the link this host created, restore the saved 0x100 bytes, wipe all
  copies of the password. Module stays loaded; foreign mounts/links are never deleted.

## Known limit (read this)
The module has no credential input except field 3 of the NAND SMB setting. While connected the
password therefore sits in that NAND user setting (plain ANSI), exactly as Aurora writes it. It is
never written to a file, never logged, wiped from RAM, and restored on disconnect. If the console
loses power while connected, reconnect and disconnect (or Restore) to clear it.

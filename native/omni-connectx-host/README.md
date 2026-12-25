# OmniConnectXHost.xex

Boot component (DashLaunch plugin) that brings up ConnectX for Omni360 without Aurora.
Built with VS2010 + Xbox 360 XDK 2.0.21256.3. This folder holds source and docs only; the
built `OmniConnectXHost.xex` is shipped in the Desktop preview kit, not in git. See
`INSTALL.md` and `TEST-ON-XBOX.md` in this folder.

## Files
- `OmniConnectXHost.cpp` - host source (load module, write config, SmbStartup, link, probe, channel thread)
- `OmniCxChannel.h` - channel layout + result codes (shared contract with Omni)
- `OmniConnectXHost.def` - export `OmniCxGetChannel @1`
- `OmniConnectXHost.vcxproj`, `xex.xml`, `build.ps1` - VS2010 / XDK project and build script
- `INSTALL.md` - console install, exact `Hdd1:\OmniConnectXHost.ini`, launch.ini line and one-step rollback
- `TEST-ON-XBOX.md` - ordered physical Xbox test list
- `HOST-DESIGN.md` - host design notes and credential policy

Build output (`Build/`) is ignored and not in git. Build with `build.ps1` (VS2010 + XDK) or
copy the built XEX from the Desktop preview kit. The host XEX is 32768 bytes, SHA256
`8385d238f5e910747ac8e48d2d0647c5cdf2cb3196fa5d08b21f77a352b67e5b`.

## Host INI (`Hdd1:\OmniConnectXHost.ini`, optional)
```
[OmniConnectX]
Module=Hdd1:\Plugins\connectx.xex
```
Search order: `\Device\Harddisk0\Partition1\OmniConnectXHost.ini`,
`\Device\Harddisk0\Partition1\Omni\OmniConnectXHost.ini`, `Hdd1:\...`, the same two on `Usb0:`
and the root of `\Device\Mass1`/`Usb1:`. Default `Module` is
`\Device\Harddisk0\Partition1\Plugins\connectx.xex`. Paths may use `Hdd1:\`, `Usb0:\`..`Usb3:\`,
a device path, or a name relative to the INI folder. The INI holds no credentials.

## Channel (for the Omni side)
The XDK has no `CreateFileMapping` and the 360 kernel exports no named sections, so the channel
is one page (`OmniCxChannel`, 0x1000 bytes) inside the host module, reached through export 1:

```c
HANDLE h; XexGetProcedureAddress fn = NULL;
OmniCxChannel *(*getChannel)(void);
XexGetModuleHandle("OmniConnectXHost.xex", &h);
XexGetProcedureAddress(h, 1, &getChannel);
OmniCxChannel *ch = getChannel();
```
(Same method Omni already uses for `launch.xex` exports in `src/Launch.cpp`.)

Request/response (serialised, one at a time):
1. Write `server`/`share`/`user` and the UTF-16LE password into `pass` (as `uint16_t*`;
   `passLen` is in UTF-16 code units, max 14), set the length fields, clear `status[0]`,
   write `reqOp`, then increment `reqSeq`.
2. Wait until `rspSeq == reqSeq` (poll with `Sleep(10)`, timeout 15000 ms). Read `state`,
   `lastResult`, `lastDetail`, `status` (UTF-16LE plain words).
3. The host zero-fills `pass`/`passLen` after every operation. The Omni side should zero its
   own copy too. Never put the password in a file.

Ops: `OCX_OP_CONNECT` (1), `OCX_OP_DISCONNECT` (2), `OCX_OP_STATUS` (3), `OCX_OP_RESTORE` (4,
same as disconnect). States: `OCX_IDLE` 0, `OCX_MOUNTED` 2, `OCX_FAILED` 3.
Results: `OCX_OK` 0, `OCX_ERR_NO_MODULE` 0x8001, `OCX_ERR_STARTUP` 0x8002, `OCX_ERR_CONFIG`
0x8003, `OCX_ERR_LINK` 0x8004, `OCX_ERR_UNREACHABLE` 0x8005, `OCX_ERR_BAD_REQUEST` 0x8007,
`OCX_ERR_AUTH` 0x8009, `OCX_ERR_NOT_FOUND` 0x800A, `OCX_ERR_ACCESS` 0x800B.
`lastDetail` carries the raw failing code (module load NTSTATUS, `SmbStartup` HRESULT, or the
Win32 error / NTSTATUS from the `ConnX:` probe).

Request limits: server 1..15 chars (host uppercases a-z, no `\` or `/`), share 1..127 chars,
user 0..63 chars, pass 0..14 chars; printable ASCII only, no TAB.

## What the host does
- Boot (`DllMain`): read INI, start the worker thread, load `connectx.xex` and resolve ordinal 23
  (`SmbStartup`). It does not call `SmbStartup`, change config or create a link at boot.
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

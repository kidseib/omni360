# HOST-DESIGN — `OmniConnectXHost.xex` (revised after pass 5)

Status: BUILT (VS2010 + XDK 2.0.21256.3, 0 warnings, 0 errors, 32768 bytes,
SHA256 `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134`, pass 20 boot-safe
entry). Not yet run on a console. Read with `FINDINGS.md` pass 4 and pass 6 (pass 5 section),
`INSTALL.md`, `TEST-ON-XBOX.md`.

Pass 20 note: the first host build stopped Josh's console at boot. The rebuilt host entry
(`DllMain`) only inits the channel, writes one line to `Hdd1:\OmniConnectXHost.log` and
returns `TRUE`. The worker thread, INI read and `connectx.xex` load happen only when Omni
calls export 1 (`OmniCxGetChannel`). Channel layout, export 1 and result codes are unchanged.

## 1. The simpler truth
`connectx.xex` installs **its own** callback table (RVA 0x27A10) and takes **no** host callbacks.
It takes its whole SMB configuration from one NAND user setting, category 3, index 0x10:

```
"<ComputerName>\<SharePath>\t<Username>\t<Password>\t"      (0x100 bytes, ANSI, trailing TAB)
```

That string is exactly what Aurora's writer 0x2B6D60 builds and passes to
`ExSetXConfigSetting(3, 0x10, buf, 0x100)` (call site 0x2B6E7C). Proof in `FINDINGS.md` pass 5.
Consequences:
- **The password IS the third TAB field.** There is no fourth field, no folding into another
  field, no credential file, no other channel. Any design that keeps the password out of that
  setting cannot log in with a username/password; only guest/no-auth access is possible then.
- The host does not supply tables, does not call `NbtNetbios`, and does not talk to the module
  except through its export ordinal 23 `SmbStartup`.

## 2. What the host does
1. **Boot** (DashLaunch `[Plugins]`, `XexLoadImage(path, 8, 0, NULL)`, line
   `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`; DashLaunch uses `Hdd:`, not `Hdd1:`): the
   entry only zeroes the channel, sets version/state, writes one log line to
   `Hdd1:\OmniConnectXHost.log` and returns `TRUE`. No thread, no INI read, no module load, no
   config change, no link, no `SmbStartup` call at boot.
   On the **first channel call** (Omni calls export 1 `OmniCxGetChannel`): start the worker
   thread; the worker reads the INI for `Module=<connectx.xex path>` (default
   `Hdd1:\Plugins\connectx.xex`), loads the module and resolves ordinal 23.
2. **Connect** (request on the channel):
   - validate fields (server <= 15, share <= 127, user <= 63, pass <= 14, ASCII, no TAB);
     uppercase a-z in the computer name;
   - save the current 0x100 bytes of setting (3, 0x10) in RAM (if the read fails, do not write);
   - build `"<PC>\<Share>\t<User>\t<Pass>\t"` and write it with
     `ExSetXConfigSetting(3, 0x10, buf, 0x100)` (wipe the buffer afterwards);
   - call `SmbStartup()` (ordinal 23, no args, HRESULT); on `hr < 0` roll back;
   - `ObCreateSymbolicLink("\??\ConnX:", "\Network\Smb")`. If the name already exists: do NOT
     delete it; use it only if `\??\ConnX:\*` opens, otherwise report `OCX_ERR_LINK`;
   - verify `\??\ConnX:\Xbox360\System` opens (`FindFirstFileA`, 3 tries). If that returns
     "not found" but the share root `\??\ConnX:\*` opens, report mounted with a note. Any other
     failure: delete own link, restore saved config, report the mapped reason and raw code.
3. **Disconnect / Restore**: delete only the link this host created, restore the saved 0x100
   bytes, wipe password copies. The module stays loaded. A link the host did not create is never
   deleted.

## 3. Channel (revised: no named mapping exists on the 360)
The XDK has no `CreateFileMapping`/`MapViewOfFile`, and `xboxkrnl` exports no
`NtCreateSection`/`NtMapViewOfSection`. Cross-process communication therefore uses the same
mechanism Omni already uses for DashLaunch: call an export of the system module.

- The channel is a static `OmniCxChannel` (0x1000 bytes, layout in `OmniCxChannel.h`) inside the
  host module, exported at **ordinal 1** (`OmniCxGetChannel`, `OmniConnectXHost.def`).
- Omni gets it with `XexGetModuleHandle("OmniConnectXHost.xex", &h)` then
  `XexGetProcedureAddress(h, 1, &fn)` then `fn()`.
- Omni writes fields, `reqOp`, increments `reqSeq`; the host thread polls every 100 ms, handles
  the op, writes `state`/`lastResult`/`lastDetail`/`status`, sets `rspSeq = reqSeq`
  (`InterlockedExchange`). Omni polls `rspSeq == reqSeq` with `Sleep(10)` (suggested timeout
  15 s). One request at a time. The host zero-fills `pass`/`passLen` after every op.
- Result codes: `OCX_OK 0`; `OCX_ERR_NO_MODULE 0x8001`, `OCX_ERR_STARTUP 0x8002`,
  `OCX_ERR_CONFIG 0x8003`, `OCX_ERR_LINK 0x8004`, `OCX_ERR_UNREACHABLE 0x8005`,
  `OCX_ERR_BAD_REQUEST 0x8007`, `OCX_ERR_AUTH 0x8009`, `OCX_ERR_NOT_FOUND 0x800A`,
  `OCX_ERR_ACCESS 0x800B`. `lastDetail` = raw failing code.

## 4. Error reporting reality (pass 5)
- `SmbStartup` returns only 0 or 0x80004005 (redirector start). It does not contact the PC and
  cannot report wrong password, unreachable server or missing share.
- The module's config read is internal (RVA 0x16008, not an export). On a config read failure
  or blank fields it silently uses defaults (`"Xenon 0001"` at module image 0xD5C, `"Xenon 0.1"`
  at 0xD67). No error reaches a caller.
- Real reasons surface only when a file operation first touches `ConnX:`. The host probes
  `ConnX:\Xbox360\System` and maps the Win32 error (or raw NTSTATUS) to a plain-word status:
  - 1326 / 0xC000006D or 86 / 0xC000006A or 1317 / 0xC0000064 or 2202 -> `OCX_ERR_AUTH`
    ("Wrong username or password", "Wrong password", "That username does not exist on the PC");
  - 5 / 0xC0000022 or 1385 -> `OCX_ERR_ACCESS`;
  - 67 / 0xC00000CC or 53 / 0xC00000BE -> `OCX_ERR_NOT_FOUND` ("Share not found", "PC not found");
  - 1231, 1232, 1203, 1234, 121, 64, 59, 0xC000023C, 0xC000023D, 0xC00000C0 -> `OCX_ERR_UNREACHABLE`.
- The module's own "CX: ..." strings (image offsets 0x6FC..0x1320) are DbgPrint log text only,
  not return values. Omni cannot read them from an API.

## 5. Credential policy (stated plainly)
- Requirement on file: password in RAM only, never in NAND or a file.
- Proven fact: the module reads the password only from field 3 of the NAND SMB setting.
- What the host does: the password is never written to a file, never logged, lives in the
  channel page only while an op runs (host wipes it after), and is written to the NAND setting
  only for the duration of a connection; disconnect (or Restore) puts the saved 0x100 bytes back.
  This is the only way to log in with a username/password on this module. A connection that
  drops (power loss) leaves the setting holding the password until the next successful
  connect+disconnect or Restore; reboot alone does not restore it (the saved bytes were in RAM).
- If the NAND must never hold the password: leave Username/Password blank and configure the PC
  for Guest access; the module then sends its built-in default names, which a Guest share may
  accept. Username/password login is not possible in that mode.

## 6. Windows PC side
The module is a NetBIOS/SMB1 client. On the PC: enable the "SMB 1.0/CIFS File Sharing Support"
feature including the Server part, enable File and Printer Sharing, allow it in the firewall,
share the folder. For user/password: a local account with a non-blank password of at most 14
characters (module field 3 cap 0xF), read access on the share. Computer name <= 15 characters
(NetBIOS), uppercase recommended. Blank password is not usable (module substitutes its default).

## 7. Signing and load
- Built with the XDK's `imagexex` defaults; no `/KEYS` and no retail encryption step. `xextool`
  is not installed in this XDK, so the file was not re-signed. It is the same kind of image
  (DLL module flags 0x0000000A, `<sysdll/>`, export container) that DashLaunch plugins/FSD use;
  DashLaunch loads it with `XexLoadImage(path, 8, 0, NULL)` from `launch.ini [Plugins]`.
- Not proven on Josh's console. First test is `TEST-ON-XBOX.md`.

## 8. Open risks to check on the console
1. `XexGetModuleHandle("OmniConnectXHost.xex", &h)` from a title: expected to work like
   `"launch.xex"`; unverified for a second system module name.
2. Whether the host module's memory page is readable/writable from the title when called via the
   export (DL exports work; same module class).
3. Probe from the host (system thread) uses explicit `\??\ConnX:\...` paths; verified only by
   reading how `\System??` vs `\??` resolution works.
4. Does a mount made by the boot-resident host survive a title launch? The host stays loaded, but
   the redirector's session and the temp drive names may be per-process; test step in
   `TEST-ON-XBOX.md`.
5. `ConnX:\Games` as a location implies the share root contains a `Games` folder (or use
   `ConnX:\` for the share root).

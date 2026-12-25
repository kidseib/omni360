# INSTALL — OmniConnectXHost.xex

Files: `OmniConnectXHost.xex` (built, 32768 bytes, in the Desktop preview kit), this folder's
`native/omni-connectx-host/` source, and the ConnectX module `connectx.xex` (from Aurora/ConnectX;
Omni does not ship it). All edits below are yours to make on your console; nothing in this
repository changes your console.

## 1. Copy files to the console

| From | To on console |
|---|---|
| `OmniConnectXHost.xex` from the Desktop preview kit (SHA256 `8385d238f5e910747ac8e48d2d0647c5cdf2cb3196fa5d08b21f77a352b67e5b`) | `Hdd1:\Plugins\OmniConnectXHost.xex` |
| `INSTALL.md` step 2 text (new file) | `Hdd1:\OmniConnectXHost.ini` |
| `connectx.xex` (existing ConnectX module) | e.g. `Hdd1:\Plugins\connectx.xex` (path must match `Module=` below) |

Create `Hdd1:\Plugins\` if it does not exist. Other folders work too; use the same paths in the
next two sections.

## 2. Host INI (no secrets in it)

`Hdd1:\OmniConnectXHost.ini`:

```ini
[OmniConnectX]
Module=Hdd1:\Plugins\connectx.xex
```

`Module` accepts `Hdd1:\...`, `Usb0:\...`..`Usb3:\...`, a device path
(`\Device\Harddisk0\Partition1\...`), or a name relative to the INI folder. If the INI is
missing, the host uses `Hdd1:\Plugins\connectx.xex`. The host looks for the INI at:
`Hdd1:\OmniConnectXHost.ini`, `Hdd1:\Omni\OmniConnectXHost.ini`, root of `Usb0:`/`Usb1:` and
their `Omni\` folders.

## 3. DashLaunch plugin line (approve this edit yourself)

DashLaunch plugins are listed in `launch.ini` under `[Plugins]`, slots `plugin1`..`plugin5`,
each value an XEX path. Add this one line in the `[Plugins]` section (use the first free slot;
here slot 3):

```ini
plugin3 = Hdd1:\Plugins\OmniConnectXHost.xex
```

Keep a copy of the old file first (`launch.ini` -> `launch.ini.bak`). Do not edit any other
DashLaunch setting. Example of the section after the edit:

```ini
[Plugins]
plugin1 = ...
plugin2 = ...
plugin3 = Hdd1:\Plugins\OmniConnectXHost.xex
```

Quotes are not used around the path. Write the path exactly as it appears on the console.

## 4. Reboot and check

Reboot the console. DashLaunch loads `[Plugins]` with `XexLoadImage(path, 8, 0, NULL)` at boot
(before any dash). The host reads its INI, starts its worker thread, loads `connectx.xex` and
resolves export ordinal 23 (`SmbStartup`).

If the module is not found or not loadable the host does not stop the console. Its channel shows
state `OCX_FAILED` (3), result `0x8001`, and a status line such as
`connectx.xex was not found or could not be loaded (module error 0x........). Check Module= in
OmniConnectXHost.ini`. Fix:
- check `Module=` spelling and drive (`Hdd1:\` = internal HDD partition 1, `Usb0:\` = first USB);
- confirm the file is named `connectx.xex` and is the ConnectX module (not a renamed plugin);
- put a copy beside the INI as `connectx.xex` and set `Module=connectx.xex` to test a relative path;
- check that the module is the same system module Aurora's ConnectX uses.

## 5. Rollback in one step

Open `launch.ini`, delete (or comment with `//`) the `plugin3 = Hdd1:\Plugins\OmniConnectXHost.xex`
line, save, reboot. Nothing else was changed; no NAND setting is modified at boot. The host files
can stay on the HDD unused.

## 6. Windows PC share (must be set up for the module)

The ConnectX module is a NetBIOS/SMB1 redirector. On Windows 10/11:
1. Enable the optional feature `SMB 1.0/CIFS File Sharing Support` (includes the SMB1 Server).
   SMB1 is old and insecure; use it only on your home network.
2. Enable File and Printer Sharing in the network profile and allow it in the firewall.
3. Share the folder (for example `Games` on `DESKTOP-XXXX`). Put a test folder
   `Xbox360\System` in the share if you want the full readiness check; the host also accepts a
   share without it (status says so).
4. Credentials, pick one:
   - **User/password (recommended, normal Windows login):** a local Windows account with a
     password of **14 characters or fewer** (the module copies the third field with a 15-char
     limit, including the terminator). Give that account Read on the share. In Omni type the
     Windows user name (max 63 chars) and password. A blank Windows password does not work: the
     module replaces an empty field with its built-in default names.
   - **Guest (only if you refuse to let NAND hold a password):** enable the Guest account and
     "Turn off password protected sharing", give Guest Read on the share. Leave Username and
     Password empty in Omni. The module then sends its defaults (user `Xenon 0001`, password
     `Xenon 0.1`, module image 0xD5C/0xD67); a Windows Guest share normally accepts them. This
     may vary with Windows version.

Limits enforced by the host/module: computer name 1..15 chars (NetBIOS; a-z is uppercased by the
host; no `\` or `/`), share 1..127 chars, user 0..63 chars, password 0..14 chars, printable
ASCII only, no TAB.

## 7. What the host stores where

- INI: module path only. No credentials.
- Shared channel (in the host module's memory): server, share, user, password while a request
  runs; the host wipes the password after each request.
- NAND user setting category 3, index 0x10: the 3-field SMB config, including the password as
  the third TAB field **while connected**. This is the module's only credential input (same as
  Aurora). Disconnect/Restore writes the saved old bytes back. If the console loses power while
  connected, the password stays in that setting until the next Connect then Disconnect (or
  Restore).
- The link `\??\ConnX:` -> `\Network\Smb`, created on Connect only if the name is free, deleted on
  Disconnect only if the host created it.

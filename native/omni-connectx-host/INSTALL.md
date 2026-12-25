# INSTALL — OmniConnectXHost.xex

Files: `OmniConnectXHost.xex` (built, 32768 bytes, in the Desktop preview kit), this folder's
`native/omni-connectx-host/` source, and the ConnectX module `connectx.xex` (from Aurora/ConnectX;
Omni does not ship it). All edits below are yours to make on your console; nothing in this
repository changes your console.

## 1. Copy files to the console

| From | To on console |
|---|---|
| `OmniConnectXHost.xex` from the Desktop preview kit (SHA256 `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134`) | `Hdd1:\Plugins\OmniConnectXHost.xex` |
| `INSTALL.md` step 2 text (new file) | `Hdd1:\OmniConnectXHost.ini` |
| `connectx.xex` (existing ConnectX module) | e.g. `Hdd1:\Plugins\connectx.xex` (path must match `Module=` below) |

Create `Hdd1:\Plugins\` if it does not exist. Other folders work too; use the same paths in the
next two sections. File paths on the HDD use `Hdd1:`; only the DashLaunch `launch.ini` plugin
line uses `Hdd:` (section 3).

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
their `Omni\` folders. The INI is read by the host worker only after Omni calls the channel,
not at boot.

## 3. DashLaunch plugin line (approve this edit yourself)

**Path rule:** DashLaunch recognises `Hdd:`, not `Hdd1:`. A line written as
`plugin3 = Hdd1:\Plugins\OmniConnectXHost.xex` is skipped silently by DashLaunch (no error,
no plugin load). Write the plugin line exactly as shown below:

```ini
plugin3 = Hdd:\Plugins\OmniConnectXHost.xex
```

**File format:** `launch.ini` must be plain ASCII text. DashLaunch rejects a UTF-16 file.
Use a plain text editor and save as ASCII/ANSI, not Unicode.

**No `.bak` is read:** DashLaunch never reads `launch.ini.bak`. Keeping a backup is still
recommended for you, but the backup is not a recovery file.

**USB recovery path (set this up BEFORE you add the plugin line):** DashLaunch reads a
`launch.ini` at the root of a FAT32 USB stick **before** the one on the HDD. To make a
recovery stick:
1. Format a USB stick as FAT32 (for example with `fat32format`).
2. Copy your current working `launch.ini` to the root of the stick as `launch.ini`, then
   check its contents and that it is plain ASCII. This copy has no host plugin line.
3. With the stick inserted, reboot once and confirm the console reaches the dash as before.
4. Keep the stick ready. If a later boot hangs after you add the plugin line, power off,
   insert the recovery stick, and boot. The console reads the stick's `launch.ini` and reaches
   the dash. Then fix or remove the plugin line on the HDD and remove the stick.

DashLaunch plugins are listed in `launch.ini` under `[Plugins]`, slots `plugin1`..`plugin5`,
each value an XEX path. Add this one line in the `[Plugins]` section (use the first free slot;
here slot 3):

```ini
plugin3 = Hdd:\Plugins\OmniConnectXHost.xex
```

Keep a copy of the old file first (`launch.ini` -> `launch.ini.bak`). Do not edit any other
DashLaunch setting. Example of the section after the edit:

```ini
[Plugins]
plugin1 = ...
plugin2 = ...
plugin3 = Hdd:\Plugins\OmniConnectXHost.xex
```

Quotes are not used around the path. Write the path exactly as it appears on the console.

## 4. Reboot and check

Reboot the console. DashLaunch loads `[Plugins]` with `XexLoadImage(path, 8, 0, NULL)` at boot
(before any dash). The host entry (`DllMain`) does **nothing but init the channel, write one
log line and return**: no thread, no INI read, no module load, no config write, no link. The
console must reach the dash as before.

Check the log on the console at `Hdd1:\OmniConnectXHost.log` (for example with FTP or a file
manager). After the first boot with the host loaded it must contain one line like:

```
[12345] entry reached (DLL_PROCESS_ATTACH); boot path does init and log only; no thread, no INI, no module load
```

The worker thread starts only when Omni360 calls export 1 (`OmniCxGetChannel`) on its first
ConnectX screen open. It then reads the INI, loads `connectx.xex`, resolves export ordinal 23
(`SmbStartup`) and logs `Omni called OmniCxGetChannel; starting worker thread` followed by
`worker thread started ...` and the module result. The log holds no credentials.

If Omni's ConnectX row says the host is not running, check that the `launch.ini` line uses
`Hdd:` and not `Hdd1:`, that `launch.ini` is plain ASCII, and that the file is at
`Hdd1:\Plugins\OmniConnectXHost.xex`.

If the module is not found or not loadable the host does not stop the console. Its channel shows
state `OCX_FAILED` (3), result `0x8001`, and a status line such as
`connectx.xex was not found or could not be loaded (module error 0x........). Check Module= in
OmniConnectXHost.ini`. Fix:
- check `Module=` spelling and drive (`Hdd1:\` = internal HDD partition 1, `Usb0:\` = first USB);
- confirm the file is named `connectx.xex` and is the ConnectX module (not a renamed plugin);
- put a copy beside the INI as `connectx.xex` and set `Module=connectx.xex` to test a relative path;
- check that the module is the same system module Aurora's ConnectX uses.

## 5. Rollback in one step

Power off. If the console does not reach the dash, insert the recovery USB stick (section 3)
and boot. Then open `launch.ini`, delete (or comment with `//`) the
`plugin3 = Hdd:\Plugins\OmniConnectXHost.xex` line, save as plain ASCII, reboot (without the
stick). Nothing else was changed; no NAND setting is modified at boot. The host files can stay
on the HDD unused.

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
- Log `Hdd1:\OmniConnectXHost.log`: step lines only, no usernames, passwords, computer names
  or share names.

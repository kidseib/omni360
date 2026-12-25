## Current status (pass 21 and later — 2026-12-25)

Status: the pass 21 split moved ConnectX, NetISO (with the PC bridge), the
`OmniConnectXHost.xex` source and docs, and the provider tests to the separate
[community plugins repository](https://github.com/kidseib/omni360-community-plugins).
The core repository keeps the dashboard, library, store, themes, plugin host
(`plugins/PluginRegistry.h`), SDK (`plugins/sdk`) and catalog client. The core
XEX no longer contains the ConnectX settings screen, host client or network
locations; folder games and NetISO tiles under `Hdd1:\NetISO` still launch as
ordinary folder games. The pass 21 test summary is in
`CHANGELOG.md` (the plugin host, installer, catalog and launch-provider tests
were updated for source plugins and pass on the PC).

Current ConnectX host testing status, the pass 9 host build (32768 bytes, SHA256
`6aacff73d6554b0b1ad8122dc9bd06bc43feedd2c410ef6a0be766ee93e019bc`, not yet run
on a console) and the exact next console test steps are in the plugin repository:
`docs/STATUS.md` and `native/omni-connectx-host/TEST-ON-XBOX.md`.

Proven on console so far: Omni360 `0.44.0-plugin-preview.8` starts and reaches
the OmniConnectXHost channel; the boot-safe host entry (empty `DllMain`) boots;
the host loaded `connectx.xex` from `Hdd1:\Plugins\connectx.xex` and returned the
settings-validation message. Not working yet: ConnectX rejects the settings
(password is likely over 14 characters or a field is in the wrong format), and
no host log was found. The `ConnX:` mount, SMB reads, ConnectX game launch and
Disconnect restore are not tested yet. The core plugin runtime loader is still
pending.

The pass 20 and earlier sections below are kept as history.

## Pass 20 — boot-safe host and `Hdd:` plugin path (no Omni code change; physical Xbox boot test required)

Status: docs and host source only. No Omni source changed, so version string stays
`0.44.0-plugin-preview.8`. The pass 20 candidate `Omni360.xex`, 22,466,560 bytes, SHA256
`B46C727A5D71C657EA1BAFCB0C79D498B200921EDA6972200E53F350FA46C9B6`, was rebuilt from commit
`9ebaab5` with VS2010 Ultimate + XDK 2.0.21256.3 (0 errors, 0 warnings; `BUILD-INFO.txt`
matches that commit) to confirm no regression. The bytes differ from the pass 19 build
(`C42D78C4...`, commit `9b65a95`) only because the XEX carry a build timestamp and commit
id; the Omni source is the same. Final docs commit follows `9ebaab5` (docs only).

What changed:
- **Boot-safe host.** Josh's console black-screened at boot with the first host plugin line.
  The host was rebuilt: `DllMain` only inits the channel, writes one log line and returns
  `TRUE`. No thread, no INI read, no module load, no config write at boot. The worker thread
  and the `connectx.xex` load happen only when Omni calls export 1 (`OmniCxGetChannel`).
  Channel layout, export 1 and result codes are unchanged, so Omni needs no change.
  New host: 32768 bytes, SHA256
  `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134`.
- **Log.** The host writes step lines to `Hdd1:\OmniConnectXHost.log` (ASCII, one line per
  step, no credentials). After the first boot with the host loaded it holds one `entry
  reached ...` line. The `Omni called OmniCxGetChannel; starting worker thread` line appears
  only after Omni opens its ConnectX screen.
- **Docs bug fixed.** DashLaunch recognises `Hdd:`, not `Hdd1:`. A `plugin3 =
  Hdd1:\Plugins\OmniConnectXHost.xex` line is skipped silently. Every doc, INI example and
  test step now uses `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`. File paths read by our
  own code (for example `Hdd1:\OmniConnectXHost.ini`) keep `Hdd1:`.
- **`launch.ini` must be plain ASCII.** DashLaunch rejects a UTF-16 file.
- **USB recovery.** A `launch.ini` at the root of a FAT32 USB stick is read before the HDD
  one. It is the recovery path when a plugin line stops the boot. A `.bak` file is never read
  by DashLaunch.

### Pass 20 boot test order on the Xbox

Do these in order. Make the recovery stick before you add the plugin line.

1. **Recovery USB first.** Format a USB stick as FAT32. Copy your current working
   `launch.ini` (with no host plugin line) to the root of the stick as `launch.ini`. Check it
   is plain ASCII. Insert the stick, reboot, and confirm the console reaches the dash.
   Keep the stick ready.
2. **File on the HDD.** Copy the new `OmniConnectXHost.xex` to
   `Hdd1:\Plugins\OmniConnectXHost.xex` and verify SHA256
   `cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134`. Make sure
   `Hdd1:\OmniConnectXHost.ini` holds `[OmniConnectX]` and
   `Module=Hdd1:\Plugins\connectx.xex`.
3. **Edit `launch.ini`.** Back it up as `launch.ini.bak` for yourself (DashLaunch never reads
   a `.bak`). Check the file is plain ASCII, not UTF-16. In `[Plugins]` add one line in a
   free slot:
   `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`
   (use `Hdd:`, not `Hdd1:`). Do not change any other setting.
4. **Reboot.** The console must reach the dash as before, with no dialog and no wait. If it
   hangs, power off, insert the recovery USB stick, boot to the dash, remove the plugin line
   from the HDD `launch.ini`, save as plain ASCII, reboot without the stick, and report it.
5. **Check the log.** Open `Hdd1:\OmniConnectXHost.log`. Expect one line like
   `[ticks] entry reached (DLL_PROCESS_ATTACH); boot path does init and log only; no thread,
   no INI, no module load`. No worker line yet.
6. **Then Omni.** Launch your existing preview.8 `Omni360.xex` and open Settings → Plugins →
   Network games (ConnectX). This first channel call starts the host worker. The row must
   show `Host: Ready. ConnectX module loaded`. The log now also shows `Omni called
   OmniCxGetChannel; starting worker thread`, the INI path, the module path and `module load
   ok...`.
7. **Continue with the pass 19 steps below** (Connect, network location, launch from `ConnX:`,
   Disconnect). Report the console/exploit version and exact messages. Redact passwords.

## Pass 19 candidate — OmniConnectXHost boot host client and ConnX: mount (physical Xbox tests still required)

Status: source built after pass 19. Version string: `0.44.0-plugin-preview.8`.
(Pass 20 rebuilt the same source; the kit now carries the pass 20 hash
`B46C727A5D71C657EA1BAFCB0C79D498B200921EDA6972200E53F350FA46C9B6` from commit `9ebaab5`.)
Candidate: `Omni360.xex`, 22,466,560 bytes, SHA256
`C42D78C4B67A695A4B40A8B600D0834857695BFBB23B6CA05D9204DE01437913`, built
on 2026-12-24 (UTC 2026-12-25) with VS2010 Ultimate + XDK 2.0.21256.3 from
source commit `9b65a95` on `master`; `BUILD-INFO.txt` matches that commit and
the build log has 0 errors, 0 warnings. Final docs commit follows it (docs
only). Host XEX copied to the Desktop kit: 32768 bytes, SHA256
`8385d238f5e910747ac8e48d2d0647c5cdf2cb3196fa5d08b21f77a352b67e5b`.

What changed since preview.7:
- New source/docs folder `native/omni-connectx-host/` (no XEX, no module binary, no build
  output in git). The built `OmniConnectXHost.xex` is in the Desktop preview kit only
  (32768 bytes, SHA256
  `8385d238f5e910747ac8e48d2d0647c5cdf2cb3196fa5d08b21f77a352b67e5b`).
- `plugins/connectx/ConnectXHostClient.h/.cpp` finds the host with
  `XexGetModuleHandle("OmniConnectXHost.xex")` + `XexGetProcedureAddress(h, 1, &fn)`,
  validates host limits (server 1-15, share 1-127, user 0-63, password 0-14, ASCII, no TAB,
  empty user/password for Guest), sends Connect/Disconnect, polls with a 15 s timeout, and never
  reports success unless the host reports mounted + OK (Connect) or idle + OK (Disconnect).
- Settings shows the live host status line (`Host: Ready. ConnectX module loaded`) before the
  first Connect. Errors say plainly: module not found, config write failed, mount link failed,
  `ConnX:\\Xbox360\\System` did not open, host busy, timeout, wrong password, share not found,
  access denied, or host not running.
- `ConnX:` is accepted beside `ConX:` in Settings, network locations, scanning, provider claims
  and launch. Default folder is `ConnX:`; saved `ConX:` settings still work.
- Credentials: password only in session memory and the host channel message; never in
  `settings.txt`, logs or files. Omni wipes its session copy after Connect; the host wipes the
  channel copy after every operation. The module itself reads the password from the SMB config
  field, so the host saves the old 0x100 bytes in RAM, temporarily writes
  `"<Computer>\<Share>\t<User>\t<Pass>\t"` to category 3 / index 0x10 while connected, and
  restores the saved bytes on Disconnect. A crash or power loss while connected can leave it
  there until the next Connect and Disconnect (or Restore). No-password route: use a Guest share
  and leave Username and Password empty (see `native/omni-connectx-host/INSTALL.md` section 6).

### Ordered steps on the Xbox (do in this order)

Use a separate dashboard folder; back up `settings.txt` and `launch.ini` privately. Do not
change DashLaunch, Aurora, drivers or NAND from a PC. Stop if boot does not reach the dash;
roll back first (delete the one plugin line and reboot).

1. Copy the kit's `OmniConnectXHost.xex` to `Hdd1:\\Plugins\\OmniConnectXHost.xex` (verify
   SHA256 `8385d238f5e910747ac8e48d2d0647c5cdf2cb3196fa5d08b21f77a352b67e5b`). Confirm your
   ConnectX module is at `Hdd1:\\Plugins\\connectx.xex` (or change `Module=` below).
2. Create `Hdd1:\\OmniConnectXHost.ini` with exactly these two lines (no credentials):
   ```ini
   [OmniConnectX]
   Module=Hdd1:\\Plugins\\connectx.xex
   ```
3. Back up `launch.ini` as `launch.ini.bak`. Open `launch.ini`, find `[Plugins]`, and add
   this one line using a free slot (slot 3 here):
   `plugin3 = Hdd:\\Plugins\\OmniConnectXHost.xex` (uses `Hdd:`, not `Hdd1:`; the pass 20
   section above covers the `Hdd:` rule, ASCII file format and USB recovery stick)
   Do not change any other setting. One-step rollback: delete (or `//` comment) that one line,
   save, reboot. The host files can stay on HDD unused.
4. Reboot. The console must reach the dash as before. If it hangs, roll back and report.
5. Copy the new `Omni360.xex` to a new folder such as
   `Hdd1:\\Apps\\Omni360Preview8\\Omni360.xex` and launch it manually. About must show
   `v0.44.0-plugin-preview.8`. Open Settings → Plugins → Network games (ConnectX). Before the
   first Connect, the row must show the host status line `Host: Ready. ConnectX module loaded`.
   If it shows a module-not-found status, fix `Module=` in the INI and reboot. If it shows
   `Host not running`, check the `launch.ini` plugin line and reboot.
6. Enter Server (private IPv4 or PC name, max 15 chars), Share, Folder `ConnX:` or
   `ConnX:\\Games`, Username (0-63 chars), Password (0-14 chars, session only; leave Username
   and Password empty for a Guest share), then Connect. Success must come from the host: the
   dialog shows `Connected` (or `Connected. The share has no Xbox360\\System folder`). If it
   fails, note the exact plain message (module not found, config write failed, mount link
   failed, `ConnX:\\Xbox360\\System` did not open, host busy, timeout, wrong password, share
   not found, access denied).
7. Open Settings → Library → Network locations. The ConnectX host row shows the live host
   status. Add `ConnX:\\Games` (or `ConnX:`); its row must show **Connected**. Put at least
   one extracted game folder on the share, for example `ConnX:\\Games\\Example\\default.xex`.
   Rescan; the game appears in the library with the `(ConnectX)` tag.
8. Launch that game from the library with **A**. Confirm `default.xex` starts and its
   assets/levels load over the share (report black screen, missing files, or immediate return).
9. Return to Omni and Disconnect. The host must answer `Disconnected. Previous share settings
   restored` (or `Not connected`), and `ConnX:` must no longer open. Confirm Omni did not touch
   an existing `ConX:` mount or any driver/`launch.ini` file. Also test the failure cases in
   `native/omni-connectx-host/TEST-ON-XBOX.md` section 4 (wrong password, wrong share, PC off,
   15-character password rejected before any NAND write).
10. Optional no-password Guest route: with a Windows Guest share configured, leave Username and
    Password empty, Connect, launch a game, Disconnect.
11. Power-loss note: if the console loses power while connected, the host cannot restore the
    saved SMB setting. Next boot, Connect and Disconnect (or Restore) to write the old bytes
    back. Check that no Omni log or `settings.txt` contains the password.

PC tests already passed for this source: ten C++03 host tests (new
`connectx_host_client_test`), the community catalog test, the NetISO PC self-test and bridge
tests, and the doc link check. These prove the portable host channel contract with a fake
host on a PC; they do not prove the host XEX loads at boot, mounts SMB, or launches from
`ConnX:` on an Xbox.

## Pass 18 candidate — network library locations (physical Xbox tests still required)

Status: source built after pass 18. Version string: `0.44.0-plugin-preview.7`.

Candidate: `Omni360.xex`, 22,466,560 bytes, SHA256
`809E960F7331D98B8010318A765640B9FAC03553C1B9DE1E4261053D4FD9D36C`, built
on 2026-12-24 (UTC 2026-12-25) with VS2010 Ultimate + XDK 2.0.21256.3 from
source commit `9d0bb39` on `master`; `BUILD-INFO.txt` matches that commit.
Final docs commit follows it (docs only).

What changed since preview.6:
- Settings → Library → **Network locations**: Add network location accepts
  `ConX:` or a folder such as `ConX:\Games`; each is saved as its own
  `network-games-path:` line in `settings.txt`. Rows list **Rescan**, **Edit**
  and **Remove** and show **Connected**, **share not connected**, or the plain
  host message `no ConX: drive: a ConnectX host (Aurora/FSD plugin, or the Omni
  host once built) must be running` when no `ConX:` drive exists.
- Extracted Xbox 360 games on those locations are found by `default.xex`
  through the same metadata reader as local folder games. Several games per
  share, nested folders and rescans work; a folder with no readable
  `default.xex` (for example half copied) is not listed.
- Network games appear in the normal game library beside local games with the
  same sort, filters, search and detail page, and a visible `(ConnectX)` tag.
  A local copy of the same game is preferred over the network copy.
- Launch uses the recorded network folder's `default.xex`; if the share or file
  is gone it shows a plain message and stays in the dashboard. Omni never
  creates, changes or disconnects a mount it did not create.
- Network locations scan and launch even when the ConnectX plugin switch is
  off. NetISO and local scans are unchanged.
- Native ConnectX SMB mount is still **BLOCKED** (see
  `docs/dev/CONNECTX-MOUNT-MISSION.md`). This build uses any `ConX:` mount an
  existing host has already created; it does not mount SMB itself.

PC tests already passed for this source: nine C++03 host tests
(`network_library_test` is new), the community catalog test, the NetISO PC
self-test and bridge tests, and the doc link check. These prove the model,
scanner, merge rules and plain messages on a PC; they do **not** prove SMB
reads, artwork loading or launch from a share on an Xbox.

### Windows 11 share before Xbox testing

Follow the kit's `WINDOWS-11-SHARE.md` (and `docs/dev/CONNECTX-NETISO.md`):
SMB1 enabled on an isolated private LAN, a local account with a password,
`D:\XboxShare` shared read-only with extracted game folders such as
`D:\XboxShare\Example\default.xex`, Private profile and TCP 445 allowed.
The share must be mounted as `ConX:` by an existing ConnectX host (Aurora/FSD
plugin or another already-working mount). Omni does not mount it.

### Tests on the Xbox

Use a separate dashboard folder; back up `settings.txt` and `launch.ini`
privately. Do not change DashLaunch, Aurora, drivers or NAND.

1. Copy the new XEX to a new folder such as
   `Hdd1:\Apps\Omni360Preview7\Omni360.xex` and launch it manually. About
   must show `v0.44.0-plugin-preview.7`. Confirm `launch.ini`, Aurora and
   driver files are unchanged.
2. With no `ConX:` host running, open Settings → Library. The Network
   locations section must show the plain message `no ConX: drive: a ConnectX
   host (Aurora/FSD plugin, or the Omni host once built) must be running`.
   Add network location `ConX:\Games`: the location is added and its row
   shows the same host reason (or `share not connected` if a root exists but
   the folder is missing). Local games, the library list and NetISO must still
   scan/work.
3. Start the existing ConnectX host and confirm `ConX:` is readable on the
   Xbox. Return to Settings → Library; the location row must show
   **Connected** (or rescan it with **Rescan**).
4. Put at least one valid extracted game folder in the share, for example
   `ConX:\Games\Example\default.xex`, and optionally a second nested game.
   Select **Rescan** (or Scan now). Expect the games in the normal game
   library beside local games, with their normal titles/covers and a visible
   `(ConnectX)` tag. Check search, sort/filter and the game detail page work
   for a network game. Check a game present both locally and on the share is
   listed once, from the local copy.
5. Add a half-copied test folder without a readable `default.xex` next to a
   valid game, rescan, and confirm it is not listed. Remove a valid game from
   the share, rescan, and confirm its entry disappears.
6. Launch the network game with **A** from the library (normal launch). Its
   `default.xex` starts and its own assets/levels load from the share (watch
   for missing textures/audio or an immediate return to dashboard; report what
   you see). Return to Omni and check the game's records still know the
   network location without a full rescan.
7. Disconnect/stop the share or remove the game's file, then try to launch it
   from the library. Expect a plain message (`share not connected`, or that
   `default.xex` is missing) and to stay in the dashboard. Confirm Omni did
   not alter the mount or any driver/launch.ini files.
8. Edit the location to another valid path (for example `ConX:`) and rescan;
   remove the location and confirm its games leave the library while local
   games and NetISO are untouched. Restart Omni and confirm added network
   locations persist in `settings.txt` as `network-games-path:` lines.
9. Report PASS/FAIL/NOT TESTED for each step, the console/exploit version,
   whether the host was Aurora/FSD/other, and any exact message shown. Redact
   passwords and private paths. Hardware tests are yours; no agent console is
   available.

## Pass 17 candidate — merged master, session-only credentials (physical Xbox tests still required)

Status: source built after pass 17. Merged `origin/master` (`f1850d8`, Josh's
preview.5 plugin work) and upstream `JustGillin/omni360` master (`24ebe22`,
`0.44.0-beta`). Version string: `0.44.0-plugin-preview.6`.

Candidate: `Omni360.xex`, 22,466,560 bytes, SHA256
`FF8302F17000A0CE1818072A0C3B5C7174407A2CB4A825D22E0AE7C2912D6922`, built
on 2026-12-24 with VS2010 Ultimate + XDK 2.0.21256.3 from source commit
`38aef71` on `master`; `BUILD-INFO.txt` matches that commit. Final docs
commit follows it (docs only).

Changes since preview.5:
- The old `game:\\connectx.cred` XOR password file is **gone**. Nothing reads
  or writes it. The ConnectX password lives in session memory only; Set,
  Connect, Disable, Remove, Clear and closing Omni wipe/clear it. Server,
  share, folder and username may be saved in `settings.txt`; the password and
  the words "password" value are never saved or logged.
- Reopening Settings now retries **Failed** (`SOURCE_ERROR`) community sources
  as well as not-yet-fetched (`SOURCE_IDLE`) sources, unless a fetch is already
  running.
- Native SMB mount is still **BLOCKED** (see `docs/dev/CONNECTX-MOUNT-MISSION.md`
  and `docs/dev/XDK-QUESTIONS.md`). Connect reports the explicit
  "native ConnectX mount is not implemented" reason. An ordinary title cannot
  load the module (`XexLoadImage` returns `0xC0000022`); the module speaks
  SMB1 only and reads NAND-backed config. Do not expect `ConX:` to mount from
  this build.

PC tests already passed for this source: eight C++03 host tests, the catalog
contract test, the community catalog test, the NetISO PC self-test and bridge
tests, and the doc link check. These do not prove SMB mount or Xbox behavior.

### Windows 11 desktop preparation (do this first)

Full details and security notes: `docs/dev/CONNECTX-NETISO.md` and the kit's
`WINDOWS-11-SHARE.md`. Summary:

1. Create a local Windows account with a non-empty password (for example
   `xboxshare`). Windows 11 blocks blank passwords and guest logons.
2. Create `D:\\XboxShare`, put one owned extracted game folder in it (for
   example `Example\\default.xex`). Advanced Sharing → share it; add
   `xboxshare` with Read (add Change only if saves must write). Confirm the
   folder's Security tab also grants that account.
3. Set the network profile to Private and allow File and Printer Sharing in
   Windows Firewall for Private (or an inbound TCP 445 rule for the Xbox IP).
4. Enable optional feature **SMB 1.0/CIFS File Sharing Support** (admin
   PowerShell: `Enable-WindowsOptionalFeature -Online -FeatureName SMB1Protocol -All`).
   ConnectX is SMB1-only (NT LM 0.12); SMB2/SMB3 cannot work with it. Keep
   SMB1 on an isolated private LAN only and disable it after testing with
   `Disable-WindowsOptionalFeature -Online -FeatureName SMB1Protocol`.
5. Note the PC IPv4 address (`ipconfig`), e.g. `192.168.1.50`. Optional PC
   check: `Test-NetConnection 192.168.1.50 -Port 445` must succeed.

### Tests on the Xbox

Use a separate dashboard folder; back up `settings.txt` and `launch.ini`
privately. Do not change DashLaunch, Aurora, drivers or NAND.

1. Launch the new XEX from your file manager. About must show
   `v0.44.0-plugin-preview.6`. Confirm `launch.ini`, Aurora and driver files
   are unchanged.
2. Source retry: with Allow community sources on, add a source that fails
   (for example a missing repository or PC offline). It shows **Failed** /
   Not fetched. Reopen Settings (leave and return, or restart Omni). It must
   retry automatically; with the network restored it must reach **Ready**.
   Three failed sources must still be retried; no retry while one is already
   Fetching.
3. Settings > Plugins: ConnectX and NetISO are still off on fresh settings.
   Enable ConnectX only; NetISO stays independent.
4. ConnectX rows: Connect, Disconnect, Server, Share, Folder, Username,
   Password and Native mount. Enter Server `192.168.1.50` (or PC name), Share
   `XboxShare`, Folder `ConX:`, Username `xboxshare`. Confirm invalid input is
   rejected (e.g. public `8.8.8.8`, share `a/b`).
5. Password: select Set and type the Windows password. Row must show
   `Password: Set (this session only)`, never the password. Check
   `settings.txt` and the game drive with FTP/file manager: no
   `connectx.cred` file, no password text, no `connectx-password` key.
6. Select Connect: expect the explicit native-mount-unavailable message, not
   success. `ConX:` must not be created by Omni. Dismiss it.
7. Select Clear on Password: row returns to `Not set`, username is removed
   from `settings.txt`, Server/Share/Folder stay. Select Set again and type
   the password; disable ConnectX: password clears (Set again shows `Not
   set`). Re-enable, set it, remove the plugin: password clears. Reinstall
   from source, set the password, close Omni: after relaunch it shows
   `Not set` and must be entered again. Username/Server/Share/Folder persist.
8. Select Disconnect: shows it did not start a mount and leaves any existing
   mount alone. Confirm ConnectX off / disabled still blocks.
9. Launch a local game after using the ConnectX section; it must still work.
   Check System > Plugins still lists nothing bundled and NetISO works as
   before.
10. Report PASS/FAIL/NOT TESTED per step. Actual ConX: mount, folder browse,
    file read, disconnect/reconnect of a real mount and game launch from the
    Windows 11 share remain NOT TESTED until a verified native mount exists.
    Hardware tests are yours; no agent console is available.

## Current candidate — 2026-12-24

New build to test: preview release `v0.43.0-plugin-preview.2` — `Omni360.xex`, 21,843,968 bytes, SHA256 `D8F7482A0BE7F7703DEBF91A8DD9F41C70ECB9F23C7D06509579FEA69F146A2E`, built from commit `6e7770e3439211bf7b58d92bdf53e8e86f720fe3` (`master`, upstream 0.43.0-beta plus the plugin work) on 2026-12-24 with Visual Studio 2010 Ultimate and Xbox 360 XDK 2.0.21256.3. Version string: `0.43.0-plugin-preview.2`. `BUILD-INFO.txt` matches the commit.

Release: <https://github.com/kidseib/omni360/releases/tag/v0.43.0-plugin-preview.2>. Not signed for in-app updates; install by hand in its own app folder and keep your working dashboard, `launch.ini` and softmod files.

**Hardware report (Josh, 2026-12-24): PASS** — `v0.43.0-plugin-preview.2` starts on his Xbox 360 and the NetISO toggle works. Tile scan/launch, persistence, diagnostics and other checks below are still not confirmed.

What to test first with the new build:
1. Copy it to a new folder such as `Hdd1:\Apps\Omni360PluginPreview\Omni360.xex`. Launch it from a file manager; check that the dashboard starts and About shows `v0.43.0-plugin-preview.2`.
2. Settings > Plugins: the three entries are off; switch Network games (NetISO) on and off. Enable SDK diagnostics, select Run test, expect PASS, then disable it and confirm Run test is gone.
3. Toggle persistence: enable SDK diagnostics, exit and relaunch; it should still be on.
4. A known-good local game starts and returns to the dashboard.
5. Upstream 0.43 fixes: Home camera reset after suspend, and Files merge folders (copy a folder into a folder with the same name: new files go in, existing files stay).
6. Only after that: NetISO tile scan and launch, driver setup, offline label, Storage exclusion and local-copy preference (section B below).

## Test record — 2026-12-24

Console test of preview release `v0.41.0-plugin-preview.1`: `Omni360.xex`, 18,337,792 bytes, SHA256 `0d4a89838459f1ff74a95b7029d26a199a5b5ae704b0f34d33a1b126ad5f66f3`, built from commit `14b2b5394f0ace5296ee32e42252acc21610ec1f` on 2026-12-22.

Confirmed on his real Xbox 360:
- **PASS** — the dashboard started (`v0.41.0-plugin-preview.1`).
- **PASS** — Settings > Plugins shows the "Network games (NetISO)" toggle.
- **PASS** — the toggle can be switched on and off.

Not confirmed yet:
- **NOT TESTED** — NetISO tile scan or launch from `Hdd1:\NetISO` (no game was launched through a NetISO tile).
- **NOT TESTED** — disabled-plugin block.
- **NOT TESTED** — offline check (`(NetISO offline)` label and blocked launch).
- **NOT TESTED** — SDK diagnostics (no result reported).
- **NOT TESTED** — Example plugin.
- **NOT TESTED** — toggle persistence after exit and relaunch.
- **NOT TESTED** — local game launch and return to dashboard.
- **NOT TESTED** — local-copy preference over a network tile, Storage totals and removal exclusion, server-off behavior, PC bridge against the console, and everything else in the checklist below.

The earlier pass 7 test and Josh's new preview.2 report both confirm dashboard startup and the NetISO toggle. No game launch or driver compatibility is inferred. Keep your working dashboard and softmod files untouched.

## 0. PC check first (no Xbox needed)
Double-click `TEST-OMNI-NETISO.cmd` (or `python OmniNetISO.py --self-test`). Expect a `PASS:` line about the loopback server, synthetic mount/read and stop. It uses no Xbox and changes nothing. If it fails, fix the PC before touching the console.

## A. Dashboard / plugin SDK first (no NetISO driver needed)
1. Keep Aurora and your existing Omni install. Back up settings.txt and launch.ini privately. Don't change DashLaunch startup, plugin slots, or BadAvatar files.
2. Copy the candidate into a new folder such as Hdd1:\Apps\Omni360PluginPreview\Omni360.xex. Launch it manually from your known-good file manager, while your homebrew environment is already active. If it won't launch, stop and report the error; don't make it your default.
3. Open Settings > Plugins. Expect Network games (NetISO), SDK diagnostics and Example plugin (SDK sample), all off on fresh settings. The Network games (NetISO) row and its toggle are confirmed on `v0.41.0-plugin-preview.1`; the rest of this step is still to check. Enable SDK diagnostics. Select Run test. Expect PASS and no reboot. Disable it; Run test should no longer be available. Enable Example plugin and run its test: expect PASS; a game whose folder is `Hdd1:\ExamplePlugin\Demo` would be blocked (it is a sample only). Disable the sample again. Enable SDK diagnostics again, exit/relaunch preview, and confirm it stayed enabled.
4. Launch a known-good local game. Exit normally back to the original dashboard. Reopen preview. Record menu navigation, any freezes, incorrect state and launch behavior.
5. Leave Network games disabled while validating above. If the candidate hangs, return to your normal dashboard using your established recovery method. On a softmod, a reboot may require rerunning your usual exploit. No firmware updates.

## B. PC bridge and network tile (only after compatible driver is established)
Read `docs/dev/BADAVATAR-NETISO.md` first. NetISO Manager documents RGH/JTAG support only. A community wiki also lists XeUnshackle for cOz's NetISO plugin, and XeUnshackle applies the RGH/JTAG patch set and loads DashLaunch plugins, but the NetISO Manager launcher and server are untested on BadAvatar/XeUnshackle. Your setup is unverified for this preview. Stop here if you do not have confirmed working NetISO driver support for your exact environment. Do not add driver slots blindly. Ask for review of the exact configuration first. See `plugins/netiso/pc/README.md` for the known facts and what to test.
1. Optional offline indicator: add `netiso-pc: <PC private IPv4>` to the preview's settings.txt (dashboard setting, not a driver setting). With the PC server off, scan `Hdd1:\NetISO` and expect the network tile to show `(NetISO offline)` and pressing A to show the blocked offline message, with no launch attempt. With no line, the tile is treated as online and the launcher's own PC-not-reachable message applies after launch.
2. On PC start START-OMNI-NETISO.cmd. Choose a folder with one personally owned known-good Xbox 360 backup (ISO or extracted folder); enter Xbox private IPv4 and its Omni FTP password if changed (blank = `xboxftp`). Use trusted LAN, no router port forward. Press Start; keep PC server running.
3. Once compatible driver is separately configured for the server address, add Hdd1:\NetISO to the preview's game library scan folders and scan. Expect one launcher tile.
4. With Network games (NetISO) disabled, select that tile from the library. Expect a clear blocked message, no mount. Enable it and retry. Expect a live mount and gameplay directly from the PC disk. Record if title ID, artwork, disc reads and return-to-dashboard work.
5. After returning to dashboard, stop the PC server; retry, record the launcher/driver failure and recovery. Do not disconnect during a save or force a shutdown merely to test.
6. Reopen preview and check a local game still works. Confirm a local copy of the same game is preferred over its network tile when both are in the library. No deletion or automatic edits of the wider library; network tiles must not count in Storage totals or its removal list.

Send the agent or ChatGPT: candidate filename + hash/commit, console model and exact exploit version, PASS/FAIL/NOT TESTED for launch, tab, toggle persistence, diagnostics, example plugin, local game, tile scan, disabled block, offline tile/message, network game boot/gameplay, return, server-off behavior, Storage exclusion, local-copy preference. Photos/video and relevant logs help; redact FTP passwords and personal paths. If the native preview fails, we still have PC/SDK host-test evidence, not a hardware success.


## Per-profile themes (new candidate; not yet run on hardware)

- Back up the dashboard's settings.txt and Wallpapers directory; use a separate
  test dashboard folder. Start signed out and note the existing default.
- Sign in to profile A. Apply an installed theme with a distinctive color,
  layout, and wallpaper. Change its accent in Personalize or Edit Home.
- Sign out, sign in to profile B, and apply another theme with a different
  wallpaper (or no wallpaper). Verify B does not get A's settings or image.
- Switch back to A through the Guide without restarting Omni360. Verify
  A's theme, accent, wallpaper, layout and fonts are restored; no B wallpaper
  flashes or remains while the image loads.
- Change B again, relaunch Omni360 under each account, and verify both persisted.
  Test Ask who's playing and automatic sign-in, too.
- Sign out of every account and verify the old console-wide look returns.
- Sign in two profiles concurrently; verify the lowest signed-in controller
  slot owns the dashboard; sign it out and check the other profile's look.
- Change a shared setting (e.g. plugin toggle or game path) as A; verify
  it remains shared under B. Try deleting an unavailable theme asset and
  confirm the UI remains usable. Test a profile that changes its gamertag.
- Check locally signed in vs Live for the same profile if applicable.
- Inspect settings.txt for both profile-look snapshots, and separate files
  under Wallpapers\\Profiles\\<XUID>. Do not post profile identifiers publicly.

Host regression: from the repository root,
`g++ -std=c++03 -Wall -Wextra -pedantic plugins/tests/profile_look_test.cpp -o profile-look-test && ./profile-look-test`.


## ConnectX / NetISO follow-up (source only)

See [CONNECTX-NETISO.md](CONNECTX-NETISO.md) for configuration and acceptance checks. The prior downloadable preview does not contain the new ConnectX adapter or NetISO fixes. Build the combined source with the authorized XDK and test it separately; no physical-console verification yet.

## Source-only plugin installer — preview.4

Build this branch with the authorized XDK before testing. Old preview.2 does
not contain the installer, ConnectX changes or per-profile themes.

1. Use a separate test dashboard folder. Back up settings.txt and launch.ini
   privately; verify launch.ini, softmod and driver files don't change.
2. With a fresh settings.txt, Settings > Plugins shows no installed plugins.
   Enable community sources, add kidseib/o360p, wait for four offers. Install SDK diagnostics from source, confirm installed
   but off; relaunch and confirm still off. Enable, Run test (PASS), relaunch
   and confirm enabled. Disable, Remove, relaunch, reinstall; still off.
3. Install NetISO and ConnectX independently. Enable one without enabling the
   other. Test both together, disabling and removing independently. Check
   that missing/uninstalled/disabled provider launches are blocked and local
   game launch works. Test upgrading an existing preview.2 settings file:
   explicitly enabled/disabled states are preserved.
4. NetISO: configure private IPv4, check reachability, scan existing valid
   manager tiles, launch owned game, test server-off/reconnect and return.
   Check invalid tiles, missing cfg/default.xex, local-copy preference and
   Storage exclusion. No changes to the existing console driver.
5. ConnectX: enable with no mounted share, expect Not mounted / offline.
   Disable/re-enable; no freeze or driver change. With an already compatible
   read-only ConX: share, configure a real folder and scan; change to missing
   folder (old probe must not give a false positive), change back, try launch,
   disconnect/reconnect, then disable/remove. Actual SMB mount and game boot
   are not yet verified, especially with the user's softmod.
6. Remove and reinstall each plugin; existing config, game files and other
   plugins must remain untouched. Report candidate commit/hash, console
   model, exploit, test PASS/FAIL/NOT TESTED and logs with secrets redacted.

The catalog is fetched from GitHub; it registers compatible compiled providers. It does not fetch native packages,
load arbitrary native code, or install/modify external drivers.


## Community catalog preview — new source candidate

Use the new branch XEX (not preview.2); a separate test folder is recommended.

1. Fresh settings: official source shows Not configured and Allow community sources is off. No local install offers or source requests.
2. Enable community sources, Add source 1, type **kidseib/o360p** (preview.4 alias) or **kidseib/omni360-community-plugins**. Wait for Ready, four compatible rows. Each row is explicitly unverified.
3. If one is already installed locally, disable and Remove it first. Select Install from source for SDK Diagnostics, check installed/off, then Enable and Run test. Repeat the workflow for the Example plugin. No manual plugin files needed.
4. Install NetISO and ConnectX from the catalog; keep them off until their existing driver/server or mount is ready, then use previously documented checks.
5. Restart: source URL and registrations persist; select Refresh to reload offers. Test invalid URL and missing/invalid catalog; no unintended installation. Add a second source or edit/remove a source while a fetch is running: stale offers must not show up. Installing the same ID from a second source must not overwrite it.
6. Enable a community registration, then switch Allow community sources off. Offers disappear and community plugins turn off; previous legacy local registrations remain unchanged. Turn it on again and manually Refresh; previous community entries must stay off until explicitly enabled.
7. Verify launch.ini, softmod files, drivers and owned game folders have not been changed. Report the exact XEX commit and any failure log with secrets redacted.

Host tests parse the actual published catalog, reject malformed/oversized/unsafe inputs, check the opt-in and installation lifecycle, and run the earlier SDK tests. The console HTTPS worker and UI are NOT yet tested on hardware. Official verified catalog/signature integration and external native plugin downloads are not included.

## Preview.5 — community catalog and ConnectX settings

Source-only candidate; build it with the XDK first. Preview.4 and earlier do
not have these changes. No new XEX has been built yet.

1. Fresh settings: Settings > Plugins shows plugin sources and
   "No plugins installed". No bundled plugin or bundled catalog appears.
   Allow community sources is off.
2. Enable community sources. Add source 1 and type `maid\catalog.json`; expect
   "Source not saved" with a reason that it is a user/file path, not
   `owner/repository`. Try `kidseib/o360p` (or `kidseib/omni360-community-plugins`);
   expect Ready and 2 compatible offers (NetISO and ConnectX; the older catalog's
   extra sample IDs are skipped). Test `https://raw.githubusercontent.com/kidseib/omni360-community-plugins/main/catalog.json`
   and a missing repo; the latter must show `Failed: HTTP 404...`, not a bare
   FAILED. Reopen Settings: an unfetched or failed source retries.
3. Install NetISO from source: status installed/off, relaunch and confirm off.
   Enable, relaunch and confirm enabled. Disable, Remove, confirm gone.
   Install ConnectX the same way. If a catalog with a higher version (for
   example 1.0.1) is used, Update appears and records the new version while
   keeping the code from this build.
4. Enable ConnectX and configure Server `ErrorPC`, Share `XboxGames`, Username
   `xbox`, Folder `ConX:\Games`, and set the password for the session. Check
   that `settings.txt` stores server/share/user/folder but NOT the password,
   and that logs contain no password. Press Connect: expect the message that
   native ConnectX mount is not implemented and to use an existing `ConX:`
   mount. With a compatible ConnectX mount already present, the probe should
   show Mounted and library games on `ConX:\Games` should scan and launch.
   Disconnect must not close a mount owned by ConnectX.
5. Disable/remove ConnectX: the session password clears. Confirm `launch.ini`,
   NAND, softmod files, drivers and game folders are unchanged.
6. NetISO regression: configure `netiso-pc:`, check port reachability, scan
   and launch an owned tile, test server off/on, Storage exclusion and local
   copy preference as in the earlier checklist.

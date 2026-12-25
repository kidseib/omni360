# TEST-ON-XBOX — OmniConnectXHost.xex + Omni360 ConnectX

Host-side protocol and Omni client tests pass on a PC. The host XEX and the full boot-to-game
path have not been run on a console yet. Do the steps in order and write down what you see.
Test share: a Windows PC on the same network with SMB1 Server enabled
(`INSTALL.md` section 6), share e.g. `Games` on `DESKTOP-TEST`, containing:
- `Xbox360\System\` (empty folder is enough for the readiness check),
- `Games\` with one extracted game folder inside it (default.xex + assets).

Host XEX for these tests: 32768 bytes, SHA256
`cf94e4365c3789c4d18c925fe660957f1956d334bc071e5ec3861f9271bf6134` (pass 20, boot-safe entry).

Prepare these console files:
- `Hdd1:\Plugins\OmniConnectXHost.xex` (new hash above),
- `Hdd1:\OmniConnectXHost.ini` with `Module=Hdd1:\Plugins\connectx.xex`,
- `connectx.xex` at that path,
- the `launch.ini` line `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex` (uses `Hdd:`, not
  `Hdd1:`; a `Hdd1:` line is skipped silently by DashLaunch),
- an Omni build that talks to the host channel (`XexGetModuleHandle("OmniConnectXHost.xex",
  &h)` + export 1 `OmniCxGetChannel`, protocol in `native/omni-connectx-host/README.md`).

## 0. Before the first boot
- [ ] Make the recovery USB stick first (`INSTALL.md` section 3): FAT32 stick, a working
      `launch.ini` with no host plugin line at its root, plain ASCII. Boot once with the stick
      inserted and confirm the dash starts. Keep the stick beside the console.
- [ ] Back up `launch.ini` as `launch.ini.bak`. This backup is for you only; DashLaunch never
      reads a `.bak` file.
- [ ] Confirm `launch.ini` is plain ASCII, not UTF-16. DashLaunch rejects a UTF-16 file.
- [ ] Confirm `connectx.xex` is the exact module Aurora uses (same file size/SHA as your Aurora
      Plugins copy).
- [ ] On the PC: share visible from another PC with the same user/password (or Guest).

## 1. Boot test with the host only (do this before anything else)
- [ ] Copy the new `OmniConnectXHost.xex` to `Hdd1:\Plugins\OmniConnectXHost.xex` and verify
      the SHA256 above.
- [ ] Check the `[Plugins]` line is `plugin3 = Hdd:\Plugins\OmniConnectXHost.xex`.
- [ ] Power on. DashLaunch loads the plugin before the dash. The host entry only inits the
      channel, writes one log line and returns. The console must reach the dash as before (no
      dialog, no wait).
- [ ] Open `Hdd1:\OmniConnectXHost.log` (FTP or file manager). Expect exactly one line like
      `[ticks] entry reached (DLL_PROCESS_ATTACH); boot path does init and log only; no
      thread, no INI, no module load`. No `worker thread started` line yet: the worker starts
      only when Omni calls export 1.
- [ ] If the console hangs or the dash does not start: power off, insert the recovery USB
      stick, boot to the dash, remove the plugin line from the HDD `launch.ini`, save as plain
      ASCII, reboot without the stick, then report it. A hang here means DashLaunch could not
      load the XEX (check the `Hdd:` path and the XEX copy).

## 2. Check the host loaded (from Omni)
Open Omni's ConnectX dialog/settings screen and read the channel. This first call starts the
host worker:
- [ ] Channel reachable: `version == 1`.
- [ ] During startup the state is briefly `OCX_STARTING` (1). Then either `state == 0`
      (OCX_IDLE) and `lastResult == 0` with status `Ready. ConnectX module loaded` -> host
      loaded, `connectx.xex` loaded, ordinal 23 resolved, or `state == 3` and
      `lastResult == 0x8001` -> channel works but the module path is wrong or the module did
      not load.
- [ ] Open `Hdd1:\OmniConnectXHost.log` again. Expect `Omni called OmniCxGetChannel; starting
      worker thread`, `worker thread started ...`, the INI line, the module path line and
      `module load ok...` (or `module load FAILED ...`). No username, password, computer name
      or share name appears in the log.
- [ ] If `state == 3` and `lastResult == 0x8001`: read the status text and `lastDetail`
      (module NTSTATUS). Fix `Module=` in the INI, reboot, repeat.
- [ ] If the channel is unreachable from Omni: `XexGetModuleHandle("OmniConnectXHost.xex")` did
      not find the module or export 1. Roll back and report (this is open risk 1 in HOST-DESIGN).

## 3. Run Omni and add the location
- [ ] In the ConnectX screen enter: Computer (`DESKTOP-TEST`), Share (`Games`), Username,
      Password. Send Connect (`OCX_OP_CONNECT`).
- [ ] Expected success: `state == 2` (OCX_MOUNTED), `lastResult == 0`, status `Connected` or
      `Connected. The share has no Xbox360\System folder`. If the latter, the check folder is
      missing on the PC but the share itself opened.
- [ ] In Omni's file/location manager add `ConnX:\Games` as a location (if your games sit directly
      in the share root use `ConnX:\`; the share root is `ConnX:\`).
- [ ] Browse the location: PC files and folders from the share are listed.

## 4. Failure checks (do these once, with the PC reachable unless stated)
- [ ] Wrong password (user right): `lastResult == 0x8009`, status `Wrong username or password`,
      `lastDetail` 1326 or 86 (or NTSTATUS 0xC000006D / 0xC000006A).
- [ ] Wrong username: `0x8009`, `That username does not exist on the PC` (1317), or 1326.
- [ ] Share name wrong (PC and user right): `0x800A`, `Share not found on the PC. Check the
      share name` (67).
- [ ] Computer name wrong: `0x800A`, `PC not found. Check the computer name` (53) or
      `0x8005` unreachable (1231/1232) if the name does not resolve at all.
- [ ] PC powered off or network cable out: `0x8005`, `The PC cannot be reached on the network`
      (1231/1232/121/64).
- [ ] After every failed connect the host must have rolled back: check `ConnX:` is not mounted and
      Aurora's own ConnectX settings still show the old values (NAND setting restored).
- [ ] Field validation: a 15-character password is rejected before any NAND write with
      `0x8007` and the "Invalid settings ..." status.

## 5. Mount, launch an extracted game, confirm assets
- [ ] Connect with the correct settings; confirm `ConnX:\Games\<game>\default.xex` is visible in
      Omni's file list.
- [ ] Launch that game from the `ConnX:\Games` location.
- [ ] Confirm the game starts and loads its assets over the network: title screen appears, music
      and voice play, a level or menu loads without errors. Write down whether it worked or where
      it stopped (this is the key test for "mount survives a title launch").
- [ ] If the game starts but assets fail (black screen, missing file): note that Omni/ConnectX
      may need `ConnX:` re-linked in the title context; send the Omni debug log lines and the
      host's status.

## 6. Disconnect and confirm the config is restored
- [ ] Back in Omni, send Disconnect (`OCX_OP_DISCONNECT`).
- [ ] Expected: `state == 0`, `lastResult == 0`, status
      `Disconnected. Previous share settings restored` (or `Not connected` if nothing was
      connected).
- [ ] `ConnX:` no longer opens from Omni (location shows an error/empty) and the link the host
      created is gone.
- [ ] Previous SMB config restored: open Aurora's ConnectX settings (or whatever wrote the old
      values) and confirm the old Computer/Share/User values are there, unchanged; the old
      ConnectX target still connects exactly as before the test. If the old config was empty,
      Aurora's fields are empty again.
- [ ] Reboot. The host does not change the setting at boot; the config stays as restored.

## 7. Edge cases (optional but useful)
- [ ] Another tool already owns `ConnX:` (e.g. Aurora's ConnectX active): the host must report
      `Connected (using the existing ConnX: mount)` if that mount opens, and on Disconnect must
      NOT delete it nor restore config over it. Check Aurora's mount still works after Omni
      disconnects.
- [ ] Power loss while connected (hard power off, then boot): expect the NAND SMB setting to still
      hold the test credentials (the saved bytes were in RAM only). Then Connect + Disconnect once
      with the old settings, or use the Restore op, to clear them. Record the observed state.
- [ ] Reboot while connected: same as above; the link is gone, the setting still holds the test
      credentials until a Connect+Disconnect or Restore.

## 8. Send back
For each numbered step: pass/fail, the exact `state`, `lastResult`, `lastDetail` (hex) and the
status text, plus the game name and where the asset load stopped if it failed. Redact the
password. Do not send a screenshot that shows the password.

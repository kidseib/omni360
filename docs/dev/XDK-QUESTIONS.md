# Questions for the XDK agent (ConnectX integration)

Omni360 currently does **not** connect to the PC. The ConnectX driver mounts the
share as `ConX:` outside Omni360, and Omni360 only reads that folder. The
default folder is `ConX:` or `ConX:\Games`. On Josh's setup the share is
`\\ErrorPC\XboxGames`, username `xbox`, password `xbox`.

Omni360 now stores server, share, folder and username in `settings.txt`, keeps
the password in session memory only, and calls two marked seam functions in
`plugins/connectx/ConnectXMount.h`:

- `ConnectXConnect(config, password)`
- `ConnectXDisconnect(config)`

No native code is written yet. `OMNI_CONNECTX_NATIVE_MOUNT_VERIFIED` is 0.
Answer the questions below with verified facts from the XDK and a real console
test. Then send code as a patch file or git bundle on top of fork `master`.

Please answer each item. Each item says what is already assumed and what is
blocked.

1. **Scope: read-only adapter or real SMB start inside Omni360?**
   Assume: Omni360 only reads an existing `ConX:` mount, because the user
   says ConnectX mounts the share outside Omni360. Blocked: we cannot decide
   whether the Connect button should start SMB itself or only check the mount.
   Question: should Omni360 stay a read-only client of the ConnectX-mounted
   `ConX:` drive, or must Omni360 start the SMB connection itself? Does the
   user's softmod setup keep `ConX:` mounted across a title transition when
   Omni360 calls `XLaunchNewImage("ConX:\\...\\default.xex", 0)`?

2. **Verified XDK API and exact signatures, if Omni360 must start SMB.**
   Assume: no header, import library or prototype is available in XDK
   2.0.21256.3 for mounting an SMB share. We will not guess prototypes or use
   export ordinals from memory. Blocked: the inside of `ConnectXConnect` and
   `ConnectXDisconnect`. Question: list every verified API (name, header,
   import library, exact C declaration, calling convention, return values,
   required init order) that Omni360 may call. If none exists, say so
   explicitly.

3. **Native SMB initialization requirements.**
   Assume: `SmbStartup` takes no server/share/credentials and returns a status.
   Blocked: how a connection is configured without flash writes. Question:
   what exactly must be initialized first (XNetStartup, socket layer, SMB
   redirector, host callback table, object namespace) and which values come
   from server, share, username and password? What can be set in memory or on
   the hard drive without writing NAND or `launch.ini`?

4. **How `ConX:` is registered.**
   Assume: `ConX:` is created by the external ConnectX/Aurora/FSD host glue,
   not by Omni360. Blocked: whether an ordinary title can create or keep
   `ConX:` itself. Question: which component registers the `ConX:` drive alias
   or device, in what order does it run relative to a title, and does the
   alias survive after Omni360 exits to a game? If Omni360 must register it,
   give the verified call and exact arguments.

5. **Required binaries and libraries.**
   Assume: Omni360 must not distribute or patch proprietary ConnectX files.
   Blocked: what the XDK build needs to link or load, if anything. Question:
   list every required binary, import library, static library, header or
   prebuilt object, where it legally comes from, its exact name/version, and
   whether it may be loaded by an ordinary title. Confirm whether the
   pre-patched `connectx.xex` v2.0.20353.0 patch requires FSD/Aurora or a
   reboot, and whether a compatible module works on the user's softmod.

6. **Compatibility limits.**
   Assume: compatibility with RGH/JTAG versus BadAvatar/XeUnshackle is
   unverified, and SMB1 may be required. Blocked: what Omni360 may claim in
   the UI and docs. Question: which console setups and module versions are
   known to work, which SMB dialect and security settings are supported, and
   what failure codes appear for wrong password, unreachable server, missing
   share, or an unloaded module?

7. **Exact integration requirements for this code.**
   Assume: the UI calls `ConnectXConnect` and `ConnectXDisconnect` only, and
   the password is never written to `settings.txt` or logs. Blocked: where to
   place native code in `ConnectXMount.h`. Question: confirm that this seam is
   sufficient, say whether the connection call blocks and whether it must run
   on a worker thread, what timeout/retry rules apply, what must happen on
   plugin Disable/Remove and on disconnect, and whether Omni360 may tear down
   a mount it did not create. Send the implementation as a patch or bundle
   against fork `master`, and include a short build and console test note.

8. **Build and validation.**
   Assume: the XDK PC has Visual Studio 2010 Ultimate and Xbox 360 XDK
   2.0.21256.3, and builds with `tools\build_plugin_preview.ps1`. Question:
   confirm the build command and XEX output path, then test in this order:
   fresh settings (no plugins installed), community source `kidseib/o360p`
   (Ready, 2 compatible offers), install both providers (stay off), enable
   ConnectX, set Server `ErrorPC`, Share `XboxGames`, Username `xbox`,
   Folder `ConX:\Games`, enter the password for the session, check the
   existing-mount probe, press Connect (expected message until native code
   lands), launch a local game, launch an extracted game on the mounted
   share, disable/remove, and confirm `launch.ini`, NAND, softmod and driver
   files are unchanged.

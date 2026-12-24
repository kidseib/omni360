# NetISO on BadAvatar / XeUnshackle: what is known and what is not

This note collects public facts only. It is not a compatibility claim, not a
driver guide and not permission to change `launch.ini`. This project has not
tested any build on a console and has not installed or configured NetISO.

## What is known

- **NetISO** ([XeFreedom/NetISO](https://github.com/XeFreedom/NetISO), originally
  the cOz NetISO plugin) is an Xbox 360 system plugin that serves disc images
  from a PC on the local network. The plugin itself does not include a server;
  NetISO Manager is a third-party (GPL-3.0) server and launcher tool built on it.
- **NetISO Manager**
  ([HB-Agadir/NetISO-Manager](https://github.com/HB-Agadir/NetISO-Manager))
  documents RGH or JTAG with Aurora 0.7b and DashLaunch, the NetISO plugin, a
  Windows PC and a local network. Its author reports testing on one Trinity
  console (dashboard 17559, Aurora 0.7b.2). Its README says nothing about
  BadUpdate, ABadAvatar or XeUnshackle.
- **ConsoleMods wiki** for NetISO lists DashLaunch "already installed with RGH
  / JTAG or XeUnshackle", Aurora 0.7b and the NetISO files as requirements. A
  wiki list is a community summary, not a test report for this launcher.
- **XeUnshackle** ([Byrom90/XeUnshackle](https://github.com/Byrom90/XeUnshackle))
  runs with Xbox360BadUpdate, applies the same hypervisor and kernel patch set
  used for RGH/JTAG NAND images, supports retail and devkit signed executables
  and loads a modified DashLaunch (`launch.xex`) from memory. It is not
  permanent: the console returns to stock when powered off or rebooted. Its
  release notes call it beta and say "No further plugin tests were performed."
- **BadUpdate / ABadAvatar** are non-persistent software exploits for dashboard
  17559. ABadAvatar is an automatic entry point for the same BadUpdate exploit.
  Every cold boot needs the exploit again.
- **DashLaunch**: the ConsoleMods wiki warns that installing or uninstalling
  DashLaunch to NAND on a FreeMyXe or XeUnshackle/BadUpdate console bricks a
  retail NAND. XeUnshackle already brings a DashLaunch build in memory, so a
  NAND install is not needed and must not be attempted.

## What is unverified

- NetISO Manager's launcher, server and pinned modules on BadAvatar, ABadAvatar
  or XeUnshackle. No published test was found.
- Loading the NetISO plugin in a DashLaunch plugin slot under XeUnshackle, and
  whether it coexists with other plugins on that setup.
- Omni360 (the existing dashboard, this preview, or its NetISO provider) on any
  console. On 2026-12-24 the pass 7 preview (`v0.41.0-plugin-preview.1`) started
  on Josh's Xbox 360 and Settings > Plugins showed the "Network games (NetISO)"
  toggle, which can be switched. The newer `v0.43.0-plugin-preview.2` build also starts on Josh's Xbox and its NetISO toggle works, but no network game launch has been confirmed. Nothing NetISO-specific has run on a console
  yet: tile scan, launch, driver, live disc reads and Guide return are NOT
  TESTED.
- Live disc reads through the plugin on this setup, returning to the dashboard
  through the Guide button, and recovery after the PC server stops or the PC
  sleeps.
- Any claim that a wiki requirement list proves the combination works.

## Safe order of checks on Josh's console

Do these in order. Stop at the first failure and report it; do not move on to
the network test to "see if it works anyway".

1. Keep the existing dashboard, Aurora and softmod files untouched. Back up
   `settings.txt` and `launch.ini` privately first. Do not change DashLaunch
   startup, plugin slots or BadAvatar files for this test.
2. Run the PC self-test first, with no Xbox involved: double-click
   `TEST-OMNI-NETISO.cmd` (or `python OmniNetISO.py --self-test`). Expect the
   `PASS:` line. If it fails, fix the PC before touching the console.
3. Copy the candidate `Omni360.xex` to its own app folder (for example
   `Hdd1:\Apps\Omni360PluginPreview\Omni360.xex`) and start it manually from
   your known-good file manager inside the working homebrew environment. Do not
   make it the default dashboard.
4. In the preview, with **Network games (NetISO)** left off: run Settings >
   Plugins > SDK diagnostics (`Run test`) and expect PASS. Launch a local game
   and return to the dashboard. Check that toggles survive closing and reopening
   the preview.
5. Check that you already have a confirmed working NetISO setup on this exact
   environment, or ask for the exact configuration to be reviewed first. If
   that is not already true, stop here. Do not add driver or plugin slots
   blindly, and do not edit `launch.ini` to make this preview work.
6. Only after step 5: on the PC start `START-OMNI-NETISO.cmd`, choose one
   personally owned known-good backup, enter the Xbox IP and Start. Add
   `Hdd1:\NetISO` to the preview's library folders and rescan. With the NetISO
   plugin disabled, selecting the tile must show the blocked message. Enable it
   and retry. Confirm real gameplay with live reads from the PC, Guide return,
   server-off behavior (not during a save) and that a local game still starts.

Optional: put `netiso-pc: <PC private IPv4>` on its own line in the preview's
`settings.txt` so network tiles show `(NetISO offline)` when the PC does not
answer and pressing A is blocked with a plain message. This is a dashboard
setting, not a driver setting. With no such line the tile is treated as online
and the launcher shows its own "PC not reachable" message after launch.

## Signs that mean stop

- The exploit does not reach homebrew, or the preview will not start, freezes
  or crashes before the library loads.
- Settings > Plugins toggles do not persist, or SDK diagnostics report FAIL.
- Any sign the NetISO plugin is missing, refuses to load, or conflicts with
  another plugin: stop before launching a tile.
- A black screen, endless timeout loop, console reboot, or hang when selecting a
  network tile or returning through the Guide.
- Video corruption, disk errors, "unrecognized disc" loops, or saves not
  recognized: stop playing that title.
- Any prompt to format a drive, update the dashboard/firmware, or write to NAND.
  Never accept it for this preview.
- If anything goes wrong, use your established recovery method, keep the logs
  and report what you saw. Do not try a second driver or slot configuration
  "just to check".

This preview never installs drivers, edits `launch.ini`, writes NAND or changes
DashLaunch settings. No NetISO hardware success is claimed; only dashboard
start and the Settings > Plugins toggle are confirmed on Xbox so far.

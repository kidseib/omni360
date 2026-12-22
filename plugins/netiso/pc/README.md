# Omni NetISO 0.1.0-preview

**PC bridge preview; not a complete console release.** A private LAN utility for making your own Xbox 360 ISO images and extracted game folders appear in Omni360 as existing NetISO launcher tiles. The full game stays on the PC, NAS-mounted drive or server. It reuses the existing NetISO Manager launcher and streaming protocol rather than reimplementing the disc driver.

## Windows quick start

1. Install Python 3.10+ from [python.org](https://www.python.org/downloads/windows/) with tkinter (the normal Windows installer includes it).
2. Save [OmniNetISO.py](OmniNetISO.py) and [START-OMNI-NETISO.cmd](START-OMNI-NETISO.cmd) into the same folder, then double-click the CMD. The GUI also starts by opening the Python script with Python.
3. Choose the folder containing your personally owned game backups. It can be a local disk or a mapped NAS drive. Subfolders are scanned.
4. Enter your Xbox's private IPv4 address. Open Omni360 and enable its FTP server in Settings; enter the FTP credentials shown/configured there.
5. Click **Start & Sync**. On first start, the bridge downloads the independently maintained NetISO Manager source modules and existing launcher from a pinned GitHub revision, verifying each file before use. It sends only the small launcher and configuration for each title to `Hdd1:\NetISO`. Folder, IP and FTP username are saved locally; passwords are not saved.
6. In Omni360, add `Hdd1:\NetISO` as a library scan folder and rescan. Keep the bridge open while playing.

You must **already have a compatible, working NetISO console driver configured to the PC's IP**. The bridge displays the PC address to use. Refer to the separate [NetISO Manager project](https://github.com/HB-Agadir/NetISO-Manager) for its driver requirements and documentation. Do not install its plugin blindly on a new softmod or overwrite existing DashLaunch slots. This branch does not install or redistribute the driver, write `launch.ini`, touch Aurora's database, or change firewall settings. If Windows asks about firewall access, use only the private network, not public networks; do not forward port 4323 on your router. FTP sends its password unencrypted, so use your trusted LAN only.

For a first hardware test, try it with a **single known-good, owned game** and a separately established working NetISO configuration. Normal upstream Omni360 is expected to discover the local XEX tile, but this has not been verified on a real console. The experimental Omni360 source branch also has the dedicated provider, but cannot yet be built here without an authorised Xbox 360 XDK and Visual Studio 2010. RGH/JTAG is the documented upstream NetISO target; BadAvatar/XeUnshackle compatibility is not established.

## Headless Linux/Windows server

```sh
python OmniNetISO.py --root "/path/to/games" --console 192.168.1.50
```

Repeat `--root` for multiple folders. The program asks for the FTP password without displaying or saving it. Pass `--ftp-user` if yours differs. An existing pinned NetISO Manager source `app` folder can be supplied as `--netiso-source` for offline dependency setup. Serve-only mode skips tile verification; only use it with an unchanged catalog whose launchers were already successfully synced.

## Scope and validation

- Supports ISO and extracted-disc folders initially, not XBLA/GOD network mounting.
- Binds the server to the local interface used to reach the selected Xbox and accepts connections from that IP only.
- Never deletes existing folders or overwrites an existing launcher. Conflicting files are skipped; stale tiles remain on the Xbox and do not launch games not served by the current catalog. A partial verified temporary launcher can resume on the next sync. Invalid or ambiguous folders require manual review.
- Reads game data on the PC as the console requests it; not remote video streaming. No independent native NAS/SMB driver on the Xbox.
- 10 desktop tests passed, including real pinned upstream modules, synthetic game metadata, stamped XEX generation, simulated Omni360 FTP, real localhost NetISO mount and disc read. The Windows GUI and physical Xbox have not been tested. Do not treat the synthetic XEX as a playable title.

Run the desktop tests with `python -m unittest -v test_bridge` from this folder. For the protocol integration test, set the environment variable `NETISO_TEST_SOURCE` to the pinned upstream source app folder. The dependency revision and file hashes are recorded in the Python source. The source remains AGPL-3.0; upstream NetISO Manager remains GPL-3.0.

"""Omni360 NetISO Bridge – experimental PC-side launcher sync.

SPDX-License-Identifier: AGPL-3.0-only
Uses the independently distributed GPL-3.0 NetISO Manager modules and launcher.
No console plugin installation, Aurora scripts, or game downloads.
"""
import argparse
import ftplib
import getpass
import hashlib
import io
import ipaddress
import json
import os
from pathlib import Path
import queue
import socket
import sys
import threading
import urllib.request

VERSION = "0.1.0-preview"
REVISION = "5b841810c6694a5e1c0a1e50f775198269fd6766"
UPSTREAM = "https://raw.githubusercontent.com/HB-Agadir/NetISO-Manager/" + REVISION + "/app/"
DEPENDENCIES = {
    "netiso_god.py": "2f41b7415467c8c8220918b15e4b531f51005bd7",
    "netiso_i18n.py": "a6612c519931d54aa31dc9869f4f58863d7605a1",
    "netiso_iso.py": "3d4b1d34084210cd114d483313e28d6edfbd47b5",
    "netiso_server.py": "fb6ed2fc9efa91628a85f8b610516c68d8d07d76",
    "netiso_stfs.py": "b15b59977d09e48ac216940f5ded683037229785",
    "netiso_xdvdfs.py": "bbf8164807780fda44b95ac67c311f6cd0f42922",
    "stub.xex": "4a8ea919a9de4c200a2417f87286d4748ca74d1b"
}
ROOT = "/Hdd1/NetISO"
MAX_TILE_BYTES = 1024 * 1024
LAN_NETWORKS = tuple(ipaddress.ip_network(x) for x in
                     ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16"))

def git_blob_hash(data):
    return hashlib.sha1(("blob %d\0" % len(data)).encode("ascii") + data).hexdigest()

def lan_address(value):
    address = ipaddress.IPv4Address(value.strip())
    if not any(address in net for net in LAN_NETWORKS):
        raise ValueError("Use a private IPv4 LAN address for the Xbox (not a public IP).")
    return str(address)

def local_address(console):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.connect((console, 4323))
        return lan_address(sock.getsockname()[0])

def prepare_dependencies(folder, log, allow_download=True):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    for name, expected in DEPENDENCIES.items():
        target = folder / name
        if target.is_file():
            data = target.read_bytes()
            if git_blob_hash(data) == expected:
                continue
            # A user-provided Windows git checkout may have CRLF line endings.
            if name.endswith(".py") and git_blob_hash(data.replace(b"\r\n", b"\n")) == expected:
                continue
            raise ValueError("Unexpected dependency contents: " + str(target))
        if not allow_download:
            raise ValueError("Missing dependency: " + str(target))
        log("Fetching and verifying " + name)
        with urllib.request.urlopen(UPSTREAM + name, timeout=20) as response:
            data = response.read(MAX_TILE_BYTES + 1)
        if len(data) > MAX_TILE_BYTES or git_blob_hash(data) != expected:
            raise ValueError("Dependency did not match the pinned upstream revision: " + name)
        temporary = folder / (name + ".download")
        temporary.write_bytes(data)
        os.replace(temporary, target)
    # Import exactly these pinned module paths, not a same-name module found
    # elsewhere on sys.path. No dependency in this directory is user-written.
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(folder))
    import netiso_iso
    import netiso_server
    for module in (netiso_iso, netiso_server):
        if Path(module.__file__).resolve().parent != folder:
            raise ValueError("Conflicting NetISO dependency already loaded.")
    return netiso_iso, netiso_server, (folder / "stub.xex").read_bytes()

def valid_tile_name(name):
    # FATX-compatible, flat ASCII directory component and safe FTP argument.
    return (isinstance(name, str) and 0 < len(name) <= 42
            and name not in (".", "..") and not name.endswith((" ", "."))
            and all(32 <= ord(c) < 127 and c not in '\\/:*?"<>|' for c in name))

def list_entries(ftp, path):
    """Strict LIST parsing for Omni360's documented Unix-style FTP listing."""
    ftp.cwd(path)
    lines = []
    ftp.retrlines("LIST", lines.append)
    result = {}
    for line in lines:
        if line.startswith("total "):
            continue
        parts = line.split(None, 8)
        if len(parts) != 9 or parts[0][0] not in "-d":
            raise RuntimeError("Unrecognised FTP directory listing; refusing to modify it.")
        name = parts[8]
        if name in (".", ".."):
            continue
        key = name.lower()
        if key in result:
            raise RuntimeError("Conflicting directory entry names.")
        result[key] = (name, parts[0][0] == "d")
    return result

def read_verified(ftp, path, expected):
    result = bytearray()
    def append(data):
        if len(result) + len(data) > len(expected):
            raise ValueError("Unexpected file length: " + path)
        result.extend(data)
    ftp.retrbinary("RETR " + path, append)
    return bytes(result) == expected

def write_new(ftp, path, data):
    if not data or len(data) > MAX_TILE_BYTES:
        raise ValueError("Unexpected tile file size.")
    ftp.storbinary("STOR " + path, io.BytesIO(data))
    if not read_verified(ftp, path, data):
        raise RuntimeError("Upload verification failed: " + path)

def ensure_root(ftp):
    entries = list_entries(ftp, "/Hdd1")
    if "netiso" not in entries:
        ftp.mkd(ROOT)
    elif not entries["netiso"][1]:
        raise RuntimeError("Hdd1:/NetISO exists but is not a directory.")
    return list_entries(ftp, ROOT)

def publish_stub(ftp, path, data):
    # A scan never sees a partial executable as a valid default.xex.
    write_new(ftp, path + "/launcher.tmp", data)
    ftp.rename(path + "/launcher.tmp", path + "/default.xex")

def sync_tiles(ftp, tile_files, log):
    """Create/reuse exact launcher tiles; never delete or replace existing files.

    Returns only names safely synced to the console. The network server must
    serve exactly that accepted subset, preventing a conflicting older tile
    from silently mounting a different game.
    """
    tile_files = list(tile_files)
    seen = set()
    for name, files in tile_files:
        if not valid_tile_name(name) or name.lower() in seen:
            raise ValueError("Invalid or duplicate tile name: " + repr(name))
        seen.add(name.lower())
        if set(files) != {"default.xex", "netiso.cfg"}:
            raise ValueError("Unexpected files in launcher tile.")
        if any(not v or len(v) > MAX_TILE_BYTES for v in files.values()):
            raise ValueError("Unexpected tile file size.")
    root_entries = ensure_root(ftp)
    accepted = set()
    for name, files in tile_files:
        key = name.lower()
        existing = root_entries.get(key)
        path = ROOT + "/" + (existing[0] if existing else name)
        if existing:
            if not existing[1]:
                log("Skipped conflicting file: " + name)
                continue
            entries = list_entries(ftp, path)
            if not entries:
                # A pre-existing empty folder may be user-owned.
                log("Skipped pre-existing empty folder: " + name)
                continue
            allowed = {"default.xex", "netiso.cfg", "netiso_stub.log", "launcher.tmp"}
            if set(entries) - allowed or any(is_dir for _, is_dir in entries.values()):
                log("Skipped non-launcher folder: " + name)
                continue
            # Only resume a partial upload if its config is already identical.
            if "netiso.cfg" not in entries:
                log("Skipped folder with no NetISO config: " + name)
                continue
            identical = True
            for filename in ("netiso.cfg", "default.xex"):
                if filename in entries:
                    try:
                        if not read_verified(ftp, path + "/" + entries[filename][0], files[filename]):
                            identical = False
                    except ValueError:
                        identical = False
                        # RETR may have been aborted; don't issue additional FTP commands.
                        raise RuntimeError("Unexpected existing file size; sync stopped safely.")
            if not identical:
                log("Skipped changed launcher (leave original untouched): " + name)
                continue
            if "launcher.tmp" in entries:
                if "default.xex" in entries:
                    log("Skipped ambiguous launcher folder: " + name)
                    continue
                if not read_verified(ftp, path + "/" + entries["launcher.tmp"][0], files["default.xex"]):
                    log("Skipped incomplete temporary launcher: " + name)
                    continue
                ftp.rename(path + "/" + entries["launcher.tmp"][0], path + "/default.xex")
            elif "default.xex" not in entries:
                publish_stub(ftp, path, files["default.xex"])
            log("Verified: " + name)
        else:
            ftp.mkd(path)
            # Config first, so an interrupted upload cannot expose a launcher
            # with no config. Use a temp name for XEX and verify before rename.
            write_new(ftp, path + "/netiso.cfg", files["netiso.cfg"])
            publish_stub(ftp, path, files["default.xex"])
            log("Added: " + name)
        accepted.add(name)
    stale = set(root_entries) - seen
    if stale:
        log("%d existing folder(s) not in this scan were left untouched." % len(stale))
    return accepted

def select_tiles(iso, roots, log):
    tiles, errors = iso.scan(roots, True, True)
    for path, error in errors:
        log("Skipped %s: %s" % (path, error))
    supported = []
    for tile in tiles:
        # First preview only: disc images and extracted default.xex folders.
        if all(game.is_folder or (not game.is_god and not game.is_xbla
                                  and game.path.lower().endswith(".iso"))
               for game in tile.games):
            supported.append(tile)
    return supported

def restricted_server(module, bind, console, log):
    """Reuse the upstream NetISO protocol but accept the selected Xbox only."""
    class Server(module.NetIsoServer):
        def start(self):
            listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            try:
                listener.bind((bind, self.port))
                listener.listen(4)
            except OSError:
                listener.close()
                raise
            self._listener = listener
            threading.Thread(target=self._accept_loop, args=(listener,), daemon=True).start()
            self._on_event("server", "Listening on %s:%d for %s only" %
                           (bind, self.port, console))
        def _accept_loop(self, listener):
            while True:
                try:
                    conn, address = listener.accept()
                except OSError:
                    return
                if address[0] != console:
                    conn.close()
                    continue
                conn.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                with self._lock:
                    self._clients.add(conn)
                threading.Thread(target=self._serve, args=(conn, address[0]), daemon=True).start()
    return Server(lambda kind, msg: log(str(msg)) if kind != "trace" else None)

def start_bridge(roots, console, user, password, cache, log, sync=True, source=None):
    roots = [str(Path(p).resolve()) for p in roots]
    if not roots or not all(Path(p).is_dir() for p in roots):
        raise ValueError("Choose existing game folders.")
    console = lan_address(console)
    bind = local_address(console)
    iso, net, stub = prepare_dependencies(source or cache, log, allow_download=not source)
    log("Scanning selected folders (large libraries can take a while).")
    tiles = select_tiles(iso, roots, log)
    if not tiles:
        raise ValueError("No supported ISO or extracted Xbox 360 games found.")
    log("Found %d game tile(s)." % len(tiles))
    if sync:
        if not user or not password:
            raise ValueError("Enter the FTP credentials configured in Omni360.")
        with ftplib.FTP(timeout=20) as ftp:
            ftp.connect(console, 21)
            ftp.login(user, password)
            ftp.set_pasv(True)
            accepted = sync_tiles(ftp, [(t.name, iso.tile_files(
                stub, t, "Start Omni NetISO on your PC.", 0)) for t in tiles], log)
        tiles = [t for t in tiles if t.name in accepted]
    else:
        log("Serve-only mode: existing console launchers must match this exact catalog; FTP verification skipped.")
    if not tiles:
        raise RuntimeError("No verified tiles are available to serve.")
    server = restricted_server(net, bind, console, log)
    server.set_tiles(tiles)
    server.start()
    log("Server ready. Keep this window open while playing.")
    log("PC address for your existing NetISO console plugin: " + bind)
    log("In Omni360 add Hdd1:\\NetISO to library folders and rescan.")
    return server

def default_cache():
    return Path(os.environ.get("LOCALAPPDATA", str(Path.home() / ".cache"))) / "OmniNetISO" / REVISION

def settings_path():
    return default_cache().parent / "settings.json"

def load_settings():
    try:
        data = json.loads(settings_path().read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}

def save_settings(folder, console, user, sync):
    path = settings_path()
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(".tmp")
    temporary.write_text(json.dumps({"folder": folder, "console": console,
                                     "user": user, "sync": sync}), encoding="utf-8")
    os.replace(temporary, path)

def gui():
    import tkinter as tk
    from tkinter import filedialog, ttk
    root = tk.Tk()
    root.title("Omni NetISO " + VERSION)
    root.geometry("680x550")
    root.columnconfigure(1, weight=1)
    root.rowconfigure(8, weight=1)
    settings = load_settings()
    folder = tk.StringVar(value=settings.get("folder", ""))
    console = tk.StringVar(value=settings.get("console", ""))
    user = tk.StringVar(value=settings.get("user", "xboxftp"))
    password = tk.StringVar()
    status = tk.StringVar(value="Select a folder and connect to the Xbox.")
    sync = tk.BooleanVar(value=settings.get("sync", True))
    events = queue.Queue()
    server = [None]
    busy = [False]

    def choose():
        path = filedialog.askdirectory()
        if path:
            folder.set(path)
    ttk.Label(root, text="Game folder").grid(row=0, column=0, sticky="w", padx=12, pady=8)
    ttk.Entry(root, textvariable=folder).grid(row=0, column=1, sticky="ew", padx=5)
    ttk.Button(root, text="Browse", command=choose).grid(row=0, column=2, padx=12)
    for row, label, var in ((1, "Xbox IP", console), (2, "FTP username", user),
                            (3, "FTP password", password)):
        ttk.Label(root, text=label).grid(row=row, column=0, sticky="w", padx=12, pady=8)
        ttk.Entry(root, textvariable=var, show="*" if row == 3 else "").grid(
            row=row, column=1, columnspan=2, sticky="ew", padx=12)
    ttk.Checkbutton(root, text="Sync launcher tiles via Omni360 FTP", variable=sync).grid(
        row=4, column=0, columnspan=3, sticky="w", padx=12)
    ttk.Label(root, text="First start fetches verified NetISO Manager components. Requires an already working NetISO driver on the console. "
                        "Only use on your private LAN; no Internet port forwarding.",
              wraplength=620).grid(row=5, column=0, columnspan=3, sticky="w", padx=12, pady=8)
    logbox = tk.Text(root, height=12, wrap="word", state="disabled")
    logbox.grid(row=8, column=0, columnspan=3, sticky="nsew", padx=12, pady=8)
    def log(message):
        events.put(("log", message))
    def worker(args, do_sync):
        try:
            result = start_bridge(*args, log, sync=do_sync)
            events.put(("ready", result))
        except Exception as exc:
            events.put(("error", str(exc)))
    def start():
        if busy[0] or server[0]:
            return
        raw_folder = folder.get().strip()
        raw_console = console.get().strip()
        if not raw_folder or not raw_console:
            status.set("Enter the game folder and Xbox IP.")
            return
        try:
            if not Path(raw_folder).expanduser().is_dir():
                raise ValueError("Game folder not found: " + raw_folder)
            checked_console = lan_address(raw_console)
        except ValueError as exc:
            status.set(str(exc))
            log(str(exc))
            return
        folder.set(raw_folder)
        console.set(checked_console)
        args = ([raw_folder], checked_console, user.get(), password.get(), default_cache())
        try:
            save_settings(raw_folder, checked_console, user.get(), sync.get())
        except OSError as exc:
            log("Could not save non-secret preferences: " + str(exc))
        busy[0] = True
        start_button.configure(state="disabled")
        status.set("Scanning and syncing…")
        threading.Thread(target=worker, args=(args, sync.get()), daemon=True).start()
    def stop():
        if server[0]:
            server[0].stop()
            server[0] = None
        stop_button.configure(state="disabled")
        start_button.configure(state="normal")
        status.set("Server stopped.")
    start_button = ttk.Button(root, text="Start & Sync", command=start)
    start_button.grid(row=6, column=1, sticky="ew", padx=6)
    stop_button = ttk.Button(root, text="Stop", command=stop, state="disabled")
    stop_button.grid(row=6, column=2, sticky="ew", padx=12)
    ttk.Label(root, textvariable=status).grid(row=7, column=0, columnspan=3, sticky="w", padx=12, pady=6)
    def pump():
        while True:
            try:
                event, value = events.get_nowait()
            except queue.Empty:
                break
            if event == "ready":
                server[0] = value
                busy[0] = False
                stop_button.configure(state="normal")
                status.set("Serving games – leave this window open.")
            else:
                if event == "error":
                    busy[0] = False
                    start_button.configure(state="normal")
                    status.set("Could not start; see log.")
                logbox.configure(state="normal")
                logbox.insert("end", str(value) + "\n")
                logbox.see("end")
                logbox.configure(state="disabled")
        root.after(120, pump)
    def close():
        if busy[0]:
            status.set("Wait for the current sync to finish before closing.")
            return
        if server[0]:
            server[0].stop()
        root.destroy()
    root.protocol("WM_DELETE_WINDOW", close)
    root.after(120, pump)
    root.mainloop()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", action="version", version=VERSION)
    parser.add_argument("--root", action="append", help="game folder; repeat for multiple roots")
    parser.add_argument("--console", help="private LAN IPv4 address of your Xbox")
    parser.add_argument("--ftp-user", default="xboxftp")
    parser.add_argument("--serve-only", action="store_true", help="do not sync existing tiles")
    parser.add_argument("--netiso-source", help="app folder of the pinned upstream source (optional offline mode)")
    args = parser.parse_args()
    if not args.root and not args.console:
        gui()
        return
    if not args.root or not args.console:
        parser.error("--root and --console are both required")
    password = "" if args.serve_only else getpass.getpass("Omni360 FTP password: ")
    server = start_bridge(args.root, args.console, args.ftp_user, password, default_cache(),
                          print, sync=not args.serve_only, source=args.netiso_source)
    try:
        threading.Event().wait()
    except KeyboardInterrupt:
        server.stop()

if __name__ == "__main__":
    main()

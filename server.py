#!/usr/bin/env python3
"""
Gossip Tracker - tiny backend (Python standard library only, no installs).

What it does
  1. compiles engine/gossip_tracker.c if needed (gcc / cc / clang)
  2. starts the C engine in --api mode (it keeps the graph in memory)
  3. serves the frontend/ folder and forwards  POST /api  to the engine

All logic (graph, Dijkstra, BFS, auto-connections ...) is in the C file.
This script only moves text lines between the browser and the engine.

Run:   python server.py          (or: python3 server.py)
Open:  http://localhost:8000     (opens automatically)
"""
import http.server
import os
import shutil
import subprocess
import sys
import threading
import webbrowser

FROZEN = getattr(sys, "frozen", False)                 # True inside the packaged GossipTracker.exe
ROOT = getattr(sys, "_MEIPASS", None) or os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, "engine", "gossip_tracker.c")
EXE = os.path.join(ROOT, "engine", "gossip_tracker" + (".exe" if os.name == "nt" else ""))
WEB = os.path.join(ROOT, "frontend")
PORT = int(os.environ.get("PORT", "8000"))


def data_file():
    """Your data lives in your user folder, so it survives closing, updating or moving the app.
       Windows: %APPDATA%\\GossipTracker\\data.txt     others: ~/.gossip-tracker/data.txt
       Set GOSSIP_DATA to use another file."""
    path = os.environ.get("GOSSIP_DATA")
    if not path:
        base = os.environ.get("APPDATA") if os.name == "nt" else None
        folder = os.path.join(base, "GossipTracker") if base else os.path.join(os.path.expanduser("~"), ".gossip-tracker")
        path = os.path.join(folder, "data.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    return path


DATA = data_file()


def build_engine():
    """Use the ready-made engine if there is one; otherwise compile the C file."""
    if FROZEN or (os.path.exists(EXE) and os.path.getmtime(EXE) >= os.path.getmtime(SRC)):
        return
    for cc in ("gcc", "cc", "clang"):
        if shutil.which(cc):
            print(f"Compiling C engine with {cc} ...")
            if subprocess.run([cc, "-O2", "-o", EXE, SRC]).returncode == 0:
                return
    if os.path.exists(EXE):                         # no compiler, but a built engine exists
        return
    sys.exit("\nNo C compiler found. Use the prebuilt GossipTracker.exe (see README.md) or install gcc.\n")


class Engine:
    """One long-running C process; requests are serialised with a lock."""

    def __init__(self):
        self.lock = threading.Lock()
        self.proc = None
        self.start()

    def start(self):
        self.proc = subprocess.Popen(
            [EXE, "--api", DATA],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            text=True, encoding="utf-8", errors="replace", bufsize=1,
        )

    def ask(self, command):
        command = command.replace("\r", " ").replace("\n", " ")
        with self.lock:
            for _ in range(2):                      # second try = restart the engine
                try:
                    self.proc.stdin.write(command + "\n")
                    self.proc.stdin.flush()
                    line = self.proc.stdout.readline()
                    if line:
                        return line
                except (BrokenPipeError, OSError):
                    pass
                self.start()
        return '{"ok":false,"error":"The C engine stopped responding"}\n'


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=WEB, **kwargs)

    def guess_type(self, path):
        ctype = super().guess_type(path)
        if ctype.startswith("text/") or ctype in ("application/javascript", "application/json"):
            ctype += "; charset=utf-8"
        return ctype

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def do_POST(self):
        if self.path != "/api":
            self.send_error(404)
            return
        length = int(self.headers.get("Content-Length", 0))
        command = self.rfile.read(length).decode("utf-8", errors="replace")
        body = ENGINE.ask(command).encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):                   # keep the console quiet
        pass


if __name__ == "__main__":
    build_engine()
    ENGINE = Engine()
    server = None
    for port in range(PORT, PORT + 10):             # use the next port if busy
        try:
            server = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
            break
        except OSError:
            continue
    if server is None:
        sys.exit("Could not open a port (8000-8009 are busy).")
    url = f"http://localhost:{server.server_address[1]}"
    print(f"\n  Gossip Tracker is running at {url}\n  Your data is saved in:\n  {DATA}\n  Close this window (or press Ctrl+C) to stop.\n")
    if "--no-browser" not in sys.argv:
        threading.Timer(0.6, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        server.server_close()
        if ENGINE.proc:
            ENGINE.proc.terminate()

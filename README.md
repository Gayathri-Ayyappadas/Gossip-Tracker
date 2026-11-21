# Gossip Tracker
All logic (graph, BFS, Dijkstra, auto-connections, filters) is in **engine/gossip_tracker.c**.
`server.py` only compiles/starts that engine and serves the web page in `frontend/`.

## Run on Windows (first time)
1. Install **Python 3** from python.org (tick *Add Python to PATH*).
2. Install a C compiler (gcc): open PowerShell and run  
   `winget install BrechtSanders.WinLibs.POSIX.UCRT`  
   then close and reopen the window. (Or install MSYS2 / MinGW-w64 and add its `bin` folder to PATH.)
3. Double-click **run.bat** (or run `python server.py` in this folder).
4. Your browser opens http://localhost:8000. Press **Ctrl+C** in the window to stop.
5. On an empty graph, click **Load sample data** to try it.

Linux/macOS: `python3 server.py`. Terminal-only mode: `gcc -O2 -o gossip engine/gossip_tracker.c && ./gossip`.

## Upload to GitHub
Create a repository, then upload this whole folder (keep the `engine/` and `frontend/` folders). `data.txt` (your saved data) is created on first save.

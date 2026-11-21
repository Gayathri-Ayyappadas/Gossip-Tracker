# Gossip Tracker
All logic (graph, BFS, Dijkstra, auto-connections, filters) is in **engine/gossip_tracker.c**.
`server.py` starts that engine and serves the web page in `frontend/`.
Your data is saved automatically after every change in `%APPDATA%\GossipTracker\data.txt` (Windows) or `~/.gossip-tracker/data.txt`.

## Manual vs auto paths
Path, Tree and Top 10 prefer routes made only of manual (confirmed) edges. A person with no manual route is reached through auto edges and marked *auto-path · unconfirmed* (dashed). If an auto edge gives a shorter route than the manual one, it is shown separately as the unconfirmed alternative.

## Flags and path options
Add/Edit person -> **Flag (optional)**: 🚩 Suspect or ✅ Safe. Suspects pull routes toward them (their edges are cheaper), Safe people are never a middle point on a route and rank low as sources.
Path / Tree / Top 10 have: **Min edge strength**, **Ignore auto edges**, **Suspects only**. On the Path page, ✕ (avoid person) and ✂ (avoid connection) give the next-best route, **Suggest another path** removes the weakest connection of the path shown, **Reset removals** restores everything. Removals are temporary.

## Gangs
Sidebar -> **Gangs** lists your gangs. **New gang**: name it, fill in a member, press **Add to gang**, repeat, then **Finish** connects every member to every other member (strength blank = 50). On a gang, **Add members** connects each new member to everyone already in it. Deleting a gang keeps its edges. Gangs are saved in the data file.

## Extra fields
Sidebar -> **Fields**: add a field with an auto-edge weight (people sharing the same value get an edge of that weight; 0 = none; weights from all shared reasons add up, max 100), change its weight, or delete it. New fields appear in the person forms, vertex list and Filter. The same options exist in the C terminal menu (**10. Manage Extra Fields**): `gcc -O2 -o gossip engine/gossip_tracker.c && ./gossip`.

## Get the Windows app (no Python or gcc needed)
1. Put this folder on GitHub (see below).
2. Repo page -> **Actions** tab -> **Build Windows app** -> **Run workflow**. Wait ~2 minutes.
3. Open the finished run -> **Artifacts** -> download **GossipTracker-windows**, unzip -> `GossipTracker.exe`.
   (Or tag a release `v1.0`: the exe appears under **Releases**.)
4. Double-click `GossipTracker.exe`. If Windows says "protected your PC": **More info -> Run anyway** (the app is unsigned).
5. A black window opens and your browser shows http://localhost:8000. Close the black window to stop. Data stays saved.
Put the exe anywhere (Desktop, Documents); right-click -> Send to -> Desktop for a shortcut.

## Run from source (needs Python 3 and gcc)
`python server.py`   (Windows alternative: `py server.py`)


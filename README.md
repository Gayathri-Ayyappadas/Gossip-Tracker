# 🕵️ Gossip Tracker

> Colleges are places where gossip spreads the most, and this is something fun I created with **DSA, Graph Algorithms and simple Traversals**.
> Watch the power of algorithms correctly **predicting the gossip paths** and **finding the primary suspects**.

Every student is a **vertex**, every friendship is a **weighted edge**, and the whole college is a **graph**.
Tell the app who is friends with whom (or let it guess from branch, floor, hostel, clubs…), flag a few suspects, and it will answer questions like:

- *How did this gossip most probably reach me?* (Top 10 probable sources)
- *What is the strongest path between two people?* (Dijkstra)
- *Who is most likely behind it all?* (Primary suspects)
- *Who is connected to whom, directly and indirectly?* (BFS traversal)

The whole engine is written in plain **C** (graph, BFS, Dijkstra, scoring). A tiny Python script serves a web page on top of it.

---

## 📑 Contents

1. [Quick start (access, open, run)](#-quick-start-access-open-run)
2. [Project structure](#-project-structure)
3. [How it works (architecture)](#-how-it-works-architecture)
4. [DSA overview: data structures used](#-dsa-overview-data-structures-used)
5. [Algorithms and functions (DSA course level)](#-algorithms-and-functions-dsa-course-level)
6. [How the gossip prediction works](#-how-the-gossip-prediction-works)
7. [Using the app (page by page)](#-using-the-app-page-by-page)
8. [Data file format](#-data-file-format)
9. [Engine command reference](#-engine-command-reference)
10. [Publishing to GitHub and building the Windows app](#-publishing-to-github-and-building-the-windows-app)
11. [Limitations and ideas](#-limitations-and-ideas)

---

## 🚀 Quick start (access, open, run)

There are three ways to run it. Pick one.

### Option A: Windows app (no Python, no compiler needed)

1. Put this folder on GitHub (see [Publishing](#-publishing-to-github-and-building-the-windows-app)).
2. On the repository page open the **Actions** tab → **Build Windows app** → **Run workflow**. Wait about 2 minutes.
   (Tagging a release such as `v1.0` also builds it and attaches the exe under **Releases**.)
3. Open the finished run → **Artifacts** → download **GossipTracker-windows** and unzip it to get `GossipTracker.exe`.
4. **Double-click `GossipTracker.exe`.**
   If Windows says *"protected your PC"* choose **More info → Run anyway** (the app is not code-signed).
5. A black console window opens and your browser shows **http://localhost:8000**.
   Close the black window to stop the app. Your data stays saved.

You can keep the exe anywhere (Desktop, Documents). Right-click → *Send to → Desktop* makes a shortcut.

### Option B: Run from source (Python 3 and a C compiler)

Requirements: **Python 3** and **gcc** (or `cc` / `clang`). Nothing else, no `pip install`.

```bash
git clone <your-repo-url>
cd gossip-tracker
python server.py          # Windows alternative: py server.py   |   or double-click run.bat
```

`server.py` compiles `engine/gossip_tracker.c` automatically the first time (and again whenever the C file changes),
starts the engine, and opens **http://localhost:8000** in your browser.

### Option C: Terminal menu only (no browser)

```bash
gcc -O2 -o gossip engine/gossip_tracker.c
./gossip                  # Windows: gossip.exe
```

A text menu appears: *Add Person, Add Edge, Shortest-Path Tree, View Connections, Top 10 Probable Sources,
Filter by Parameter, Shortest Path Between Two People, Show Whole Graph, Load Sample Data, Manage Extra Fields.*
(Flags, gangs, review mode and the suspect ranking are in the web version.)

### Accessing the app

| What | Details |
|---|---|
| Address | `http://localhost:8000` (opens automatically). If port 8000 is busy the next free port up to 8009 is used; the console prints the exact address. |
| Only on your computer | The server listens on `127.0.0.1`, so nobody else on the network can open it. |
| Stop | Close the console window or press `Ctrl+C`. |
| Don't open the browser | `python server.py --no-browser` |
| Another port | Set the `PORT` environment variable, e.g. `PORT=9000 python server.py` |
| Where the data is saved | Windows: `%APPDATA%\GossipTracker\data.txt`. Linux/macOS: `~/.gossip-tracker/data.txt`. Saved after every change. |
| Another data file | Set `GOSSIP_DATA=/path/to/file.txt` before starting. |
| First time | An empty graph shows a **Load sample data** button, or just start adding people with **Add Vertex**. |

---

## 📁 Project structure

```
gossip-tracker/
├── engine/
│   └── gossip_tracker.c      ← ALL the logic: graph, BFS, Dijkstra, scoring, file saving (C)
├── frontend/
│   ├── index.html            ← the page shell
│   ├── app.js                ← the pages: graph drawing, forms, review loop, path controls
│   ├── data.js               ← dropdown reference lists (branches, states, districts)
│   └── style.css             ← look and feel
├── server.py                 ← tiny web server (Python standard library only)
├── run.bat                   ← Windows helper: runs `python server.py`
├── .github/workflows/build.yml  ← builds GossipTracker.exe on GitHub
└── README.md
```

---

## 🧩 How it works (architecture)

```
 Browser (frontend/app.js)
      │   POST /api   "PATH|3|7|manual:0;minw:0;susp:0"
      ▼
 server.py  ── passes the text line unchanged ──►  C engine (gossip_tracker.c --api)
      ▲                                                 │ keeps the graph in memory,
      │   one line of JSON back                         │ runs BFS / Dijkstra / scoring,
      └─────────────────────────────────────────────────┘ saves data.txt after each change
```

- The **C engine** owns the graph and does every algorithm. It stays running and reads one command per line.
- **server.py** only moves text lines between the browser and the engine and serves the web page.
- The **browser** draws the graph (force-directed layout in JavaScript) and shows results.

---

## 🧱 DSA overview: data structures used

| Data structure | Where it is used | Why |
|---|---|---|
| **Dynamic array** (`Person* P`, grown by `realloc`, capacity doubles: 16 → 32 → 64 …) | The list of people (vertices). A person's id is its array index. | O(1) access by id, amortised O(1) append. |
| **Graph as an array of singly linked adjacency lists** (`Node** G`, `G[u]` = head of u's list) | All friendships. Each undirected edge is stored **twice** (`G[u]` has v, `G[v]` has u). | Memory O(V + E), walking the neighbours of a vertex is O(degree). Ideal for sparse graphs like friendships. |
| **Linked-list node** (`struct node { nbr, time, manual, next }`) | One edge entry: neighbour, **strength** (weight), `manual` (1 = typed by you, 0 = auto-created). | Insert at the head in O(1). |
| **Array-based queue** (`queue[]` with `front` and `rear`) | BFS and full-graph BFS traversal. | Each vertex enters at most once, so an array of size V is enough. |
| **Visited array** (`visited[]`, also used as a bitmap of removed vertices `banv[]`) | BFS, Dijkstra, option "removed people". | O(1) check whether a vertex was already processed or is banned. |
| **Distance array `dist[]`** and **parent array `parent[]`** | BFS (hops) and Dijkstra (cost). `parent[]` is the **shortest-path tree**. | Rebuild any path by walking `parent` back to the source. |
| **Tree via parent array** | Shortest-path tree page and terminal tree printing. | A rooted tree stored as "parent of each node". |
| **Call stack (recursion)** | `print_path`, `print_tree`. | Path printing and tree printing are naturally recursive. |
| **Array of structs** | Custom fields (`Field F[]`), gangs (`Gang GR[]`, each holds an array of member ids), the ban list of removed edges (`Opts.be[][2]`). | Small, fixed-size collections. |
| **Shuffled array used as a queue** | Review Edges (Fisher–Yates shuffle in JavaScript, pop from the end). | Random order without repeats. |
| **Strings and tokenising** | `split_bar` splits a command line on `|`. Case-insensitive compare `ci_equal`. | The engine's text protocol and data file. |
| **Hash map / heap** | *Not used.* The app uses linear scans and an array-based Dijkstra on purpose, so every step is easy to follow. See [ideas](#-limitations-and-ideas). | |

---

## 🧠 Algorithms and functions (DSA course level)

`V` = number of people, `E` = number of edges, `d` = degree (friends of one person).
All code is in `engine/gossip_tracker.c`; the function name is given so you can find it.

### 1. Building the graph

| Function | What it does | DSA concept | Time |
|---|---|---|---|
| `create_person` | Adds a vertex; doubles the arrays when full. | Dynamic array, amortised analysis | O(1) amortised |
| `add_edge(u, v, w, manual)` | Adds an undirected weighted edge (two list inserts) or updates the weight if it exists. | Adjacency-list insert at head | O(d) to check, O(1) to insert |
| `find_edge(head, v)` | Linear search in a neighbour list. | Linked-list search | O(d) |
| `delete_edge` / `unlink_one` | Removes the entry from both lists. | Linked-list deletion | O(d) |
| `delete_person` | Removes a vertex: deletes its edges, shifts the arrays, renumbers every neighbour index above it, fixes gang members. | Array shifting, index re-labelling | O(V + E) |
| `freeGraph` | Frees every list. | Memory management | O(V + E) |

### 2. Automatic edges ("auto edges")

| Function | What it does | Concept | Time |
|---|---|---|---|
| `auto_weight(i, j)` | Adds up one weight for every shared reason: same district **1**, same branch **10**, same floor **10**, shared club **20**, plus your custom fields. Capped at 100. State never creates an edge. | Rule-based weighting | O(clubs² + fields) |
| `auto_link_person(i)` | Compares person *i* with everybody: creates, updates or removes the **auto** edge. **Manual edges are never touched.** | All-pairs comparison (one row) | O(V) |
| `rebuild_auto` | Runs the above for everyone after a field weight changes. | Recomputation | O(V²) |
| `reason_list` / `jwhy` | Lists *why* two people are linked (`branch: CSE`, `club: Dance`, `Hostel: H1`…). | Explanation / traceability | O(clubs + fields) |

### 3. Traversals

**BFS (Breadth-First Search)**: `bfs(s, dist, parent)`

```text
mark s visited, dist[s] = 0, enqueue s
while queue not empty:
    u = dequeue
    for every neighbour v of u:
        if v not visited: visited, dist[v] = dist[u]+1, parent[v] = u, enqueue v
```

- Gives the **fewest hops** from *s* to everybody and the BFS tree (`parent[]`).
- Used by **View Connections** (direct friends, indirect friends with their paths, and "probable" links from shared fields).
- Time **O(V + E)**, space **O(V)**.

**BFS over all components**: `bfs_all(queue)`
Starts a new BFS from every unvisited vertex, so a disconnected graph is fully listed. The queue itself is the traversal order. Used by the **Vertices** list. Time O(V + E).

**Path reconstruction**: `print_path` (recursion), `path_array`, `path_hops`
Walk `parent[]` from the target back to the source (the recursive version prints on the way back, the array version fills from the end). Time O(path length).

**Tree printing**: `print_tree`
Recursive depth-first printing of the parent array as an indented tree. Time O(V) per level scan.

### 4. Shortest paths: Dijkstra

**Dijkstra's algorithm**: `dijkstra_mode` (terminal) and `dijkstra_opt` (web, with options), `min_distance`

Stronger friendship should mean a *shorter* distance, so an edge costs `200 − strength` (so a strength of 100 costs 100 and a strength of 1 costs 199).

```text
dist[] = INF, parent[] = -1, dist[s] = 0
repeat V times:
    u = unvisited vertex with the smallest dist      ← min_distance, a linear scan
    mark u visited
    for every neighbour v of u:
        if dist[u] + cost(u,v) < dist[v]: dist[v] = dist[u] + cost(u,v), parent[v] = u
```

- Greedy choice, correct because all costs are positive.
- This is the classic **array version: O(V² + E)**. A min-heap would give O(E log V) (see [ideas](#-limitations-and-ideas)).
- The tree of `parent[]` is the **Shortest-Path Tree** page.
- `dijkstra_opt` adds options without changing the idea: *ignore auto edges*, *minimum strength*, *suspects only*, *removed people*, *removed edges*, a **suspect discount** (an edge next to a 🚩 Suspect costs a quarter, which pulls routes through suspects) and "✅ Safe people are never a middle point".

### 5. Features built on top of the traversals

| Page / function | Algorithm | Time |
|---|---|---|
| **Path between two people** (`api_path`) | Dijkstra twice: once on **manual edges only** (confirmed), once on all edges (auto allowed). The confirmed path is shown; a shorter auto-path is shown separately as *unconfirmed*. Then rebuild the path from `parent[]`. | O(V² + E) |
| **Retry / avoid a person or connection** (`parse_opts`, `opt_edge_ok`) | The removed vertices go into a ban array, removed edges into a ban list; Dijkstra simply skips them. "Suggest another path" bans the weakest edge of the path and searches again. | O(V² + E) per retry |
| **Shortest-Path Tree** (`api_tree`) | Dijkstra from one root, return `parent[]` for the drawing. People reachable only through auto edges are marked unconfirmed. | O(V² + E) |
| **Top 10 probable sources** (`api_top`) | Dijkstra twice (manual only, then all edges) gives a cost to every person. 🚩 Suspects get their cost ÷3, ✅ Safe people ×3. Then **repeated selection** picks 10 times: flagged Suspects first, then the cheapest. Probability = share of `1/cost` among the 10. | O(V² + E) + O(10·V) |
| **Primary suspects** (`api_suspects`) | One pass over the adjacency lists counts, for every person, the flagged direct neighbours split into **manual** and **auto** edges. Then repeated max-selection with a multi-key comparison picks 10. | O(V + E) + O(10·V) |
| **Gangs** (`api_gang_save`) | A gang is an array of member ids. Each **new** member is joined to every other member (clique building). Changing the gang strength rewrites all gang edges. | O(m²) for m members |
| **Filter by parameter** (`api_filter`, `matches_param`) | Linear scan of the people array, then the edges between the matches (induced subgraph). | O(V + E) |
| **Review Edges** (frontend) | Split edges into auto / manual, **Fisher–Yates shuffle** each, use the array as a queue (auto first); skipped edges go back into the queue. | O(E) per round |
| **Flags and edge reasons** (`api_set_flag`, `api_edge_why`) | Constant-time updates / lookups. | O(1) / O(d) |

### 6. Saving and loading

`save_data` writes a plain text file (to a temporary file first, then renames it, so a crash never leaves half a file). `load_data` reads it back line by line with `split_bar`. Format below.

---

## 🔮 How the gossip prediction works

**Edge cost.** `cost(u→v) = 200 − strength`. A strong friendship is a short edge.
Suspects are cheaper: if either end is a 🚩 Suspect the cost is divided by about 4, so routes are pulled through them. A ✅ Safe person is reachable but never used as a *middle* point.

**Manual beats auto.** A **manual** edge is something *you* confirmed. An **auto** edge is only a guess (same branch, club…).
Path, Tree and Top 10 search the manual-only graph first and fall back to auto edges only if no manual route exists. Auto routes are always labelled *auto-path · unconfirmed* and show *what makes them auto*. If an auto edge gives a shorter route than the manual one, it is shown separately as the unconfirmed alternative.

**Top 10 probable sources.** Each person gets the cost of their best route from the person who heard the gossip (manual routes first).
Then the list is built in this order:

1. 🚩 people you **flagged** as Suspect come first (a suspect's cost counts ÷3 in the ranking)
2. everyone else by the **cheapest route** (a ✅ Safe person's cost counts ×3, so Safe people sink)

The percentage shown is each person's share of `1/cost` among the ten listed.

**Primary suspects** (top 10, or fewer):

1. people you flagged 🚩
2. the most flagged direct connections over **manual** edges
3. the most flagged direct connections over **auto** edges (least priority)
4. the stronger connections (total strength) break the remaining ties

✅ Safe people are left out.

**Less noise.** If non-gossipers create irrelevant links, use *Minimum edge strength*, *Ignore auto edges* and *Suspects only*, or use the Review Edges loop to confirm or delete doubtful auto edges.

---

## 🖥️ Using the app (page by page)

| Sidebar page | What you do |
|---|---|
| 🕸️ **Graph** | See everyone as a network. Dashed lines = auto edges. Red outline = 🚩 Suspect, green outline = ✅ Safe. |
| 👥 **Vertices** | List of people (BFS order). 🚩 / ✅ buttons flag a person in one click (click again to clear). Edit / Delete. |
| 🔗 **Edges** | All edges with strength and type (manual / auto). |
| ➕ **Add Vertex** | Add a person: name, branch, floor, state, district, clubs, your custom fields and an optional **Flag**. Auto edges are created automatically. Typing an existing name updates that person. |
| 🤝 **Add Edge** | Add a manual friendship with a strength 1 to 100 (blank = 50). Stays open so you can keep adding. |
| 👯 **Gangs** | **New gang**: name it, add members one by one, press **Finish**: everyone gets connected to everyone. **Add members** later connects each new person to the whole gang. Changing the strength updates every gang edge. |
| 🏷️ **Fields** | Create custom fields (for example *Hostel*) with an auto-edge weight. Same value = auto edge of that weight. 0 = no edge. |
| 🔍 **Connections** | Direct friends, indirect friends with the path (BFS) and probable links from shared fields. |
| 🌳 **Shortest-Path Tree** | Dijkstra tree from one person. |
| 🎯 **Top 10 Sources** | Most probable sources of a gossip that reached one person. Flagged people first, then the strongest routes. |
| 🕵️ **Primary Suspects** | Your flagged suspects first, then the people with the most flagged direct connections (manual before auto). |
| 🧐 **Review Edges** | A loop: *Confirm / Save* (makes the edge manual at the strength you type), *Skip*, *Delete edge*, *Stop*. Modes: auto edges first then manual (default), auto only, random mix. |
| Path page | Strongest path between two people. ✕ avoids a person, ✂ avoids a connection, **Suggest another path** and **Reset removals** let you retry. Nothing is deleted from your data. |
| Filter | Show people (and their links) matching a parameter. |

Every page shows its **data structures** in small grey text under the heading.

Option bar on Path, Tree, Top 10 and Primary Suspects: **Min edge strength**, **Ignore auto edges**, **Suspects only**.

---

## 💾 Data file format

Plain text, one record per line, fields separated by `|`. You can open it in any text editor.

```
F|Hostel|10                       custom field: name | auto-edge weight
P|Asha|CSE|MLH 3|Kerala|Kochi|Dance,Coding|H1     person: name | branch | floor | state | district | clubs | custom values…
E|0|1|70|1                        edge: person index | person index | strength | manual(1) or auto(0)
Z|0|1                             flag: person index | 1 = Suspect, 2 = Safe
G|Crew|60|0,1,2                   gang: name | strength | member indexes
```

---

## 🔌 Engine command reference

The browser sends one line per command; the engine answers with one line of JSON. You can also run the engine yourself:
`./gossip --api data.txt` and type commands.

| Command | Meaning |
|---|---|
| `GRAPH` | All people, fields and edges |
| `VERTICES` / `EDGES|query` | Lists (BFS order / edge list) |
| `FILTER|key|value` | People matching a parameter and the links between them |
| `SAMPLE` | Load the sample data |
| `SAVE_PERSON|id|name|branch|floor|state|district|clubs|custom…|flag` | Create or update a person (empty id = by name) |
| `DELETE_PERSON|id` | Delete a person |
| `ADD_EDGE|a|b|strength` · `DELETE_EDGE|a|b` | Manual edge create / update / delete |
| `EDGE_WHY|a|b` | Strength, type and the reasons behind an edge |
| `SET_FLAG|id|0/1/2` | None / Suspect / Safe |
| `ADD_FIELD|name|weight` · `SET_WEIGHT|…` · `DELETE_FIELD|…` | Custom fields |
| `GANGS` · `GANG_SAVE|name|strength|id,id,…` · `GANG_DELETE|name` | Gangs |
| `CONNECTIONS|id` | BFS: direct, indirect and probable links |
| `TREE|id|opts` | Shortest-path tree |
| `PATH|a|b|opts` | Strongest path (confirmed + auto alternative) |
| `TOP|id|opts` | Top 10 probable sources |
| `SUSPECTS|opts` | Primary suspects |

`opts` is a single text such as `manual:1;minw:30;susp:1;banv:3,4;bane:1-2,5-6` (ignore auto edges; minimum strength; suspects only; removed people; removed edges).

---

## 🌐 Publishing to GitHub and building the Windows app

**First upload**

1. github.com → **New repository**.
2. Upload everything in this folder and keep the folders `engine`, `frontend` and the hidden `.github`.
   If drag-and-drop skips `.github`, use GitHub Desktop or the commands below.

**Pushing changes from your computer**

```bash
git add .
git commit -m "Describe your change"
git push
```

**Building the exe**

- Repository → **Actions** → **Build Windows app** → **Run workflow** → download the artifact **GossipTracker-windows**.
- Or tag a release: `git tag v1.0 && git push origin v1.0`. The exe appears under **Releases**.
- Whenever `engine/gossip_tracker.c` changes, rebuild the exe so it contains the new engine.
  (Running from source recompiles automatically.)

---

## 🧭 Limitations and ideas

- Dijkstra uses the simple **array version, O(V²)**. For thousands of people, a **min-heap (priority queue)** would make it O(E log V).
- Names are matched with a linear scan; a **hash map** from name to id would make look-ups O(1).
- The prediction is a *model*: it depends on the weights you give. More confirmed manual edges and flagged people make it more accurate. Use **Review Edges** to confirm or remove doubtful auto edges.
- Ideas not built yet: hop decay (gossip fades with each retelling), combining several routes into one score, a common-friends boost, suspicion spreading (personalised PageRank), flagged 2-hop paths in the suspect ranking, learning auto weights from your confirmations, edge age decay.

This is a fun project: names, flags and "suspects" are only what *you* enter. Please keep it friendly. 🙂

/*
 * ===================================================================
 *  GOSSIP TRACKER  -  the C engine (all logic lives here)
 * ===================================================================
 *  A graph of people.  Edge weight = friendship strength (1..100).
 *
 *  Data structure (adjacency list, as in the reference files):
 *      struct node { nbr; time; manual; next; }
 *
 *  Algorithms (same structure as the reference files):
 *      Insert(head, v, t)             Dijkstra file, Q2
 *      min_distance(dist,visited,n)   Dijkstra file, Q2
 *      Dijkstra with dist/visited     Dijkstra file, Q2   (+ parent[])
 *      BFS with dist/visited/parent   Dijkstra file, Q1
 *      print_path(parent, i)          Dijkstra file, Q1
 *      freeGraph / prngraph           BFS_DFS file
 *
 *  Extra fields: user-defined parameters (menu 10). People sharing a value get an
 *  auto edge of the field's weight (0 = none); the same logic serves the web API.
 *
 *  Two ways to run it:
 *      ./gossip            terminal menu (text)
 *      ./gossip --api      line protocol used by the web frontend
 *                          (one command per line, one JSON line back)
 *  Both read/write the same data file (default: data.txt).
 *
 *  Compile:  gcc -O2 -Wall -o gossip gossip_tracker.c
 * ===================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------- constants ---------------- */
#define NAME_LEN        60
#define FIELD_LEN       48
#define MAX_CLUBS       5
#define MAX_FIELDS      10      /* extra fields the user can add              */
#define LINE_LEN        4096
#define INF             1000000000

#define DEFAULT_W       50      /* strength when none is typed (average)      */
#define MAX_W           100     /* strength scale 1..100                      */
#define COST_BASE       200     /* Dijkstra edge cost = COST_BASE - strength  */
#define TOP_K           10      /* number of probable sources shown           */

#define W_DISTRICT      1       /* auto edge: same district                   */
#define W_BRANCH_FLOOR  10      /* auto edge: same branch / same floor        */
#define W_CLUB          20      /* auto edge: shared club                     */
                                /* NO auto edge for State                     */

/* ---------------- data structures ---------------- */
struct node
{
    int nbr;                    /* neighbour index                            */
    int time;                   /* edge weight = friendship strength          */
    int manual;                 /* 1 = typed by the user, 0 = auto-created    */
    struct node* next;
};
typedef struct node Node;
typedef Node** Graph;

typedef struct
{
    char name[NAME_LEN];
    char branch[FIELD_LEN];             /* "" = not entered */
    char floor[FIELD_LEN];              /* "" = not entered, e.g. "MLH 3", "LH1" */
    char state[FIELD_LEN];
    char district[FIELD_LEN];
    char club[MAX_CLUBS][FIELD_LEN];
    int  nclubs;
    char extra[MAX_FIELDS][FIELD_LEN];  /* value of each extra field ("" = none) */
    int  flag;                          /* 0 none, 1 suspect, 2 safe (optional)   */
} Person;
#define FLAG_NONE    0
#define FLAG_SUSPECT 1
#define FLAG_SAFE    2

/* an extra field: people sharing its value get an auto edge of this weight (0 = no edge) */
typedef struct { char name[FIELD_LEN]; int weight; } Field;

/* a gang: named group, everyone in it is connected to everyone (manual edges of w) */
#define MAX_GANGS        50
#define MAX_GANG_MEMBERS 200
typedef struct { char name[FIELD_LEN]; int weight; int nm; int m[MAX_GANG_MEMBERS]; } Gang;

/* ---------------- globals ---------------- */
static Gang        GR[MAX_GANGS];       /* gangs                          */
static int         ngr = 0;             /* number of gangs                */
static Person*     P = NULL;            /* people (index = vertex number) */
static Graph       G = NULL;            /* adjacency lists                */
static Field       F[MAX_FIELDS];       /* extra fields                   */
static int         nf = 0;              /* number of extra fields         */
static int         n = 0;               /* number of people               */
static int         cap = 0;             /* allocated capacity             */
static const char* datafile = "data.txt";

/* ===================================================================
 *  1. small string helpers
 * =================================================================== */
static void trim(char* s)
{
    char* p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    int l = (int)strlen(s);
    while (l > 0 && isspace((unsigned char)s[l - 1])) s[--l] = '\0';
}

/* copy, strip '|' and line breaks (they are protocol/file separators), trim */
static void copy_field(char* dst, const char* src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
    for (char* c = dst; *c; c++)
        if (*c == '|' || *c == '\n' || *c == '\r') *c = ' ';
    trim(dst);
}

static int ci_equal(const char* a, const char* b)
{
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int ci_contains(const char* hay, const char* needle)
{
    if (!needle[0]) return 1;
    for (; *hay; hay++)
    {
        const char *h = hay, *s = needle;
        while (*h && *s && tolower((unsigned char)*h) == tolower((unsigned char)*s)) { h++; s++; }
        if (!*s) return 1;
    }
    return 0;
}

static const char* dash(const char* s) { return s[0] ? s : "-"; }

/* split a line at '|' (in place). returns number of tokens */
static int split_bar(char* line, char** tok, int max)
{
    int nt = 0;
    char* p = line;
    for (;;)
    {
        tok[nt++] = p;
        if (nt >= max) break;
        char* bar = strchr(p, '|');
        if (!bar) break;
        *bar = '\0';
        p = bar + 1;
    }
    return nt;
}

/* ===================================================================
 *  2. people
 * =================================================================== */
static int has_club(const Person* p, const char* c)
{
    for (int k = 0; k < p->nclubs; k++)
        if (ci_equal(p->club[k], c)) return 1;
    return 0;
}

/* "a, b, c" -> up to MAX_CLUBS distinct clubs */
static void set_clubs(Person* p, const char* csv)
{
    char buf[LINE_LEN];
    strncpy(buf, csv, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    p->nclubs = 0;
    char* tok = buf;
    while (tok && p->nclubs < MAX_CLUBS)
    {
        char* comma = strchr(tok, ',');
        if (comma) *comma = '\0';
        char item[FIELD_LEN];
        copy_field(item, tok, FIELD_LEN);
        if (item[0] && !has_club(p, item))
            strcpy(p->club[p->nclubs++], item);
        tok = comma ? comma + 1 : NULL;
    }
}

static int find_person(const char* name)
{
    for (int i = 0; i < n; i++)
        if (ci_equal(P[i].name, name)) return i;
    return -1;
}

/* extra fields: find by name, shift out on delete */
static int find_field(const char* name)
{
    for (int k = 0; k < nf; k++)
        if (ci_equal(F[k].name, name)) return k;
    return -1;
}

/* allocate space for one more person and its (empty) adjacency list */
static int create_person(const char* name)
{
    if (n == cap)
    {
        int newcap = (cap == 0) ? 16 : cap * 2;
        P = (Person*)realloc(P, newcap * sizeof(Person));
        G = (Graph)realloc(G, newcap * sizeof(Node*));
        if (!P || !G) { fprintf(stderr, "Out of memory\n"); exit(1); }
        cap = newcap;
    }
    memset(&P[n], 0, sizeof(Person));
    copy_field(P[n].name, name, NAME_LEN);
    G[n] = NULL;
    return n++;
}

/* ===================================================================
 *  3. edges   (Insert is exactly the reference function)
 * =================================================================== */

/* Insert(head, v, t): create node with nbr value v and time t, insert at head */
Node* Insert(Node* head, int v, int t)
{
    Node* x = (Node*)malloc(sizeof(Node));
    x->nbr = v;
    x->time = t;
    x->manual = 0;
    x->next = head;
    return x;
}

static Node* find_edge(Node* head, int v)
{
    while (head != NULL)
    {
        if (head->nbr == v) return head;
        head = head->next;
    }
    return NULL;
}

/* undirected friendship: add both directions, or update the weight.
 * returns 1 if a new edge was created                                  */
static int add_edge(int u, int v, int w, int manual)
{
    Node* e = find_edge(G[u], v);
    if (e != NULL)
    {
        e->time = w;
        e->manual = manual;
        Node* e2 = find_edge(G[v], u);
        if (e2) { e2->time = w; e2->manual = manual; }
        return 0;
    }
    G[u] = Insert(G[u], v, w);  G[u]->manual = manual;
    G[v] = Insert(G[v], u, w);  G[v]->manual = manual;
    return 1;
}

static void unlink_one(int u, int v)
{
    Node** pp = &G[u];
    while (*pp)
    {
        if ((*pp)->nbr == v) { Node* x = *pp; *pp = x->next; free(x); return; }
        pp = &(*pp)->next;
    }
}

static void delete_edge(int u, int v)
{
    unlink_one(u, v);
    unlink_one(v, u);
}

/* remove vertex d: its edges, then shift the arrays and renumber */
static void delete_person(int d)
{
    for (int i = 0; i < n; i++)
        if (i != d) unlink_one(i, d);
    Node* t = G[d];
    while (t) { Node* p = t; t = t->next; free(p); }
    for (int k = d; k < n - 1; k++) { P[k] = P[k + 1]; G[k] = G[k + 1]; }
    n--;
    for (int i = 0; i < n; i++)
        for (Node* x = G[i]; x; x = x->next)
            if (x->nbr > d) x->nbr--;
    for (int g = 0; g < ngr; g++)                 /* drop / renumber gang members */
    {
        int c = 0;
        for (int k = 0; k < GR[g].nm; k++)
        {
            int id = GR[g].m[k];
            if (id == d) continue;
            GR[g].m[c++] = id > d ? id - 1 : id;
        }
        GR[g].nm = c;
    }
}

/* ===================================================================
 *  4. automatic connections  (done when a person is saved)
 *     same district -> 1 | same branch or floor -> 10 | same club -> 20
 *     State never creates an edge.  Every shared reason adds up (capped at 100).
 * =================================================================== */
static int same_district(int i, int j)
{
    if (!P[i].district[0] || !ci_equal(P[i].district, P[j].district)) return 0;
    /* same district name in two different states is not the same district */
    if (P[i].state[0] && P[j].state[0] && !ci_equal(P[i].state, P[j].state)) return 0;
    return 1;
}

static int shared_club(int i, int j)
{
    for (int k = 0; k < P[i].nclubs; k++)
        if (has_club(&P[j], P[i].club[k])) return 1;
    return 0;
}

static int same_branch(int i, int j)
{
    return P[i].branch[0] && ci_equal(P[i].branch, P[j].branch);
}

static int same_floor(int i, int j)
{
    return P[i].floor[0] && ci_equal(P[i].floor, P[j].floor);
}

static int same_extra(int i, int j, int k)
{
    return P[i].extra[k][0] && ci_equal(P[i].extra[k], P[j].extra[k]);
}

static int auto_weight(int i, int j)
{
    int w = 0;                                   /* every shared reason piles up */
    if (same_district(i, j)) w += W_DISTRICT;
    if (same_branch(i, j))   w += W_BRANCH_FLOOR;
    if (same_floor(i, j))    w += W_BRANCH_FLOOR;
    if (shared_club(i, j))   w += W_CLUB;
    for (int k = 0; k < nf; k++)                 /* user-added fields */
        if (same_extra(i, j, k)) w += F[k].weight;
    return w > MAX_W ? MAX_W : w;                /* stay on the 1..100 scale */
}

/* Re-evaluate person i against everybody else.
 *  - no edge yet and a reason exists  -> create it (auto)
 *  - auto edge                        -> follow the current reason (or remove)
 *  - manual edge                      -> never touched
 * returns the number of new edges created                               */
static int auto_link_person(int i)
{
    int made = 0;
    for (int j = 0; j < n; j++)
    {
        if (j == i) continue;
        int aw = auto_weight(i, j);
        Node* e = find_edge(G[i], j);
        if (e == NULL)
        {
            if (aw > 0) { add_edge(i, j, aw, 0); made++; }
        }
        else if (!e->manual)
        {
            if (aw > 0) add_edge(i, j, aw, 0);
            else        delete_edge(i, j);
        }
    }
    return made;
}

/* re-evaluate every auto edge (after a field weight changes or a field is deleted) */
static void rebuild_auto(void)
{
    for (int i = 0; i < n; i++) auto_link_person(i);
}

/* remove field k: shift the field list and every person's values, then drop its auto edges */
static void delete_field(int k)
{
    for (int i = 0; i < n; i++)
    {
        for (int m = k; m < nf - 1; m++) strcpy(P[i].extra[m], P[i].extra[m + 1]);
        P[i].extra[nf - 1][0] = '\0';
    }
    for (int m = k; m < nf - 1; m++) F[m] = F[m + 1];
    nf--;
    rebuild_auto();
}

#define MSG_WEIGHT "Auto weight must be 0 to 100 (0 = no automatic edges)"

static int is_builtin(const char* k)
{
    return ci_equal(k, "branch") || ci_equal(k, "floor") || ci_equal(k, "state") ||
           ci_equal(k, "district") || ci_equal(k, "club");
}

/* add an extra field. returns NULL on success, otherwise the error text */
static const char* add_field(const char* name_in, int w)
{
    char name[FIELD_LEN];
    copy_field(name, name_in, FIELD_LEN);
    if (!name[0])                                  return "Field name is required";
    if (find_field(name) >= 0 || is_builtin(name)) return "A field with that name already exists";
    if (nf >= MAX_FIELDS)                          return "At most 10 extra fields";
    if (w < 0 || w > MAX_W)                        return MSG_WEIGHT;
    copy_field(F[nf].name, name, FIELD_LEN);
    F[nf++].weight = w;
    return NULL;
}

/* change the auto weight of field k; its auto edges are recalculated */
static const char* set_field_weight(int k, int w)
{
    if (k < 0 || k >= nf)   return "Unknown field";
    if (w < 0 || w > MAX_W) return MSG_WEIGHT;
    F[k].weight = w;
    rebuild_auto();
    return NULL;
}

/* reasons why two people "probably" know each other (for display) */
static int reason_list(int i, int j, const char** out)
{
    int c = 0;
    if (same_branch(i, j))                                   out[c++] = "branch";
    if (same_floor(i, j))                                    out[c++] = "floor";
    if (P[i].state[0] && ci_equal(P[i].state, P[j].state))   out[c++] = "state";
    if (same_district(i, j))                                 out[c++] = "district";
    if (shared_club(i, j))                                   out[c++] = "club";
    for (int k = 0; k < nf; k++)
        if (same_extra(i, j, k))                             out[c++] = F[k].name;
    return c;
}

/* ===================================================================
 *  5. reference algorithms
 * =================================================================== */

/* BFS (Q1): hop distance + parent from source s */
static void bfs(int s, int* dist, int* parent)
{
    int* visited = (int*)calloc(n, sizeof(int));
    int* queue   = (int*)malloc(n * sizeof(int));
    int front = 0, rear = 0;

    for (int i = 0; i < n; i++) { dist[i] = -1; parent[i] = -1; }

    visited[s] = 1;
    dist[s] = 0;
    queue[rear++] = s;

    while (front < rear)
    {
        int u = queue[front++];
        Node* temp = G[u];
        while (temp != NULL)
        {
            int v = temp->nbr;
            if (visited[v] == 0)
            {
                parent[v] = u;
                dist[v] = dist[u] + 1;
                visited[v] = 1;
                queue[rear++] = v;
            }
            temp = temp->next;
        }
    }
    free(visited);
    free(queue);
}

/* BFS over every component: the queue itself is the traversal order.
 * (same idea as "Full DFS for disconnected graphs" in the BFS_DFS file) */
static void bfs_all(int* queue)
{
    int* visited = (int*)calloc(n, sizeof(int));
    int front = 0, rear = 0;
    for (int s = 0; s < n; s++)
    {
        if (visited[s]) continue;
        visited[s] = 1;
        queue[rear++] = s;
        while (front < rear)
        {
            int u = queue[front++];
            for (Node* temp = G[u]; temp != NULL; temp = temp->next)
            {
                int v = temp->nbr;
                if (visited[v] == 0) { visited[v] = 1; queue[rear++] = v; }
            }
        }
    }
    free(visited);
}

/* Min_Distance (Q2) */
static int min_distance(int* dist, int* visited, int nn)
{
    int min = INF, minidx = -1;
    for (int i = 0; i < nn; i++)
        if (visited[i] == 0 && dist[i] < min)
        {
            min = dist[i];
            minidx = i;
        }
    return minidx;
}

/* Dijkstra (Q2).  edge cost = COST_BASE - strength, parent[] kept.
 * only_manual = 1 -> auto (unconfirmed) edges are ignored                */
static void dijkstra_mode(int s, int* dist, int* parent, int only_manual)
{
    int* visited = (int*)calloc(n, sizeof(int));
    for (int i = 0; i < n; i++) { dist[i] = INF; parent[i] = -1; }
    dist[s] = 0;

    for (int i = 0; i < n; i++)
    {
        int u = min_distance(dist, visited, n);
        if (u == -1 || dist[u] == INF) break;
        visited[u] = 1;

        Node* temp = G[u];
        while (temp != NULL)
        {
            int v = temp->nbr;
            int w = COST_BASE - temp->time;
            if (only_manual && !temp->manual) { temp = temp->next; continue; }
            if (visited[v] == 0 && dist[v] > dist[u] + w)
            {
                dist[v] = dist[u] + w;
                parent[v] = u;
            }
            temp = temp->next;
        }
    }
    free(visited);
}

static void dijkstra(int s, int* dist, int* parent) { dijkstra_mode(s, dist, parent, 0); }

/* ---- search options used by the web API (Path / Tree / Top 10) ----
 *  only_manual : ignore auto edges            min_w : ignore edges weaker than this
 *  susp_only   : only suspects (and keep1 / keep2) may be on a route
 *  banv[]      : removed vertices             bane  : removed edges
 *  A Suspect is cheaper to reach (strong pull); a Safe person is never a middle point. */
#define MAX_BAN 64
typedef struct
{
    int only_manual, min_w, susp_only, keep1, keep2;
    char* banv;
    int nbe, be[MAX_BAN][2];
} Opts;

static int opt_edge_ok(const Opts* o, int u, const Node* t)
{
    int v = t->nbr;
    if (o->only_manual && !t->manual) return 0;
    if (t->time < o->min_w) return 0;
    if (o->banv && o->banv[v]) return 0;
    if (o->susp_only && P[v].flag != FLAG_SUSPECT && v != o->keep1 && v != o->keep2) return 0;
    for (int k = 0; k < o->nbe; k++)
        if ((o->be[k][0] == u && o->be[k][1] == v) || (o->be[k][0] == v && o->be[k][1] == u)) return 0;
    return 1;
}

static void dijkstra_opt(int s, int* dist, int* parent, const Opts* o)
{
    int* visited = (int*)calloc(n, sizeof(int));
    for (int i = 0; i < n; i++) { dist[i] = INF; parent[i] = -1; }
    dist[s] = 0;
    for (int i = 0; i < n; i++)
    {
        int u = min_distance(dist, visited, n);
        if (u == -1 || dist[u] == INF) break;
        visited[u] = 1;
        if (u != s && P[u].flag == FLAG_SAFE) continue;     /* Safe: reachable, but not a middle point */
        for (Node* t = G[u]; t != NULL; t = t->next)
        {
            int v = t->nbr;
            if (visited[v] || !opt_edge_ok(o, u, t)) continue;
            int w = COST_BASE - t->time;
            if (P[v].flag == FLAG_SUSPECT || P[u].flag == FLAG_SUSPECT) w = (w + 3) / 4; /* suspects pull routes through them */
            if (dist[v] > dist[u] + w) { dist[v] = dist[u] + w; parent[v] = u; }
        }
    }
    free(visited);
}

/* options string: "manual:0;minw:30;susp:1;banv:3,4;bane:1-2,5-6"  (all parts optional) */
static void parse_opts(const char* str, Opts* o, int keep1, int keep2)
{
    memset(o, 0, sizeof(*o));
    o->keep1 = keep1; o->keep2 = keep2;
    o->banv = (char*)calloc(n + 1, 1);
    char buf[LINE_LEN];
    strncpy(buf, str, sizeof(buf) - 1); buf[sizeof(buf) - 1] = '\0';
    for (char* part = strtok(buf, ";"); part; part = strtok(NULL, ";"))
    {
        if      (!strncmp(part, "manual:", 7)) o->only_manual = atoi(part + 7);
        else if (!strncmp(part, "minw:", 5))   o->min_w = atoi(part + 5);
        else if (!strncmp(part, "susp:", 5))   o->susp_only = atoi(part + 5);
        else if (!strncmp(part, "banv:", 5))
        {
            for (const char* q = part + 5; *q; )
            {
                int id = atoi(q);
                if (id >= 0 && id < n) o->banv[id] = 1;
                q = strchr(q, ','); if (!q) break; q++;
            }
        }
        else if (!strncmp(part, "bane:", 5))
        {
            for (const char* q = part + 5; *q && o->nbe < MAX_BAN; )
            {
                int u = atoi(q), v = -1;
                const char* d = strchr(q, '-');
                if (d) v = atoi(d + 1);
                if (u >= 0 && v >= 0 && u < n && v < n) { o->be[o->nbe][0] = u; o->be[o->nbe][1] = v; o->nbe++; }
                q = strchr(q, ','); if (!q) break; q++;
            }
        }
    }
    if (keep1 >= 0) o->banv[keep1] = 0;               /* the people you search for are never removed */
    if (keep2 >= 0) o->banv[keep2] = 0;
}

/* Print_path (Q1): recursive */
static void print_path(int* parent, int i)
{
    if (parent[i] == -1) { printf("%s", P[i].name); return; }
    print_path(parent, parent[i]);
    printf(" -> %s", P[i].name);
}

static int path_hops(int* parent, int i)
{
    int h = 0;
    while (parent[i] != -1) { h++; i = parent[i]; }
    return h;
}

/* path as an array root..i, returns its length (hops + 1) */
static int path_array(int* parent, int i, int* out)
{
    int len = path_hops(parent, i) + 1;
    for (int k = len - 1; k >= 0; k--) { out[k] = i; i = parent[i]; }
    return len;
}

/* freeGraph (BFS_DFS file) */
static void freeGraph(Graph g, int nn)
{
    if (g == NULL) return;
    for (int i = 0; i < nn; i++)
    {
        Node* temp = g[i];
        while (temp != NULL)
        {
            Node* p = temp;
            temp = temp->next;
            free(p);
        }
    }
    free(g);
}

/* ===================================================================
 *  6. search / filter helpers
 * =================================================================== */
static int person_matches(int i, const char* q)
{
    if (!q[0]) return 1;
    if (ci_contains(P[i].name, q) || ci_contains(P[i].branch, q) ||
        ci_contains(P[i].floor, q) || ci_contains(P[i].state, q) ||
        ci_contains(P[i].district, q)) return 1;
    for (int k = 0; k < nf; k++)
        if (ci_contains(P[i].extra[k], q)) return 1;
    for (int k = 0; k < P[i].nclubs; k++)
        if (ci_contains(P[i].club[k], q)) return 1;
    return 0;
}

static int valid_key(const char* k)
{
    return !strcmp(k, "branch") || !strcmp(k, "floor") || !strcmp(k, "state") ||
           !strcmp(k, "district") || !strcmp(k, "club") || find_field(k) >= 0;
}

/* does person i belong to category key = value ? */
static int matches_param(int i, const char* key, const char* val)
{
    if (!val[0]) return 0;
    if (!strcmp(key, "branch"))   return ci_equal(P[i].branch, val);
    if (!strcmp(key, "floor"))    return ci_equal(P[i].floor, val);
    if (!strcmp(key, "state"))    return ci_equal(P[i].state, val);
    if (!strcmp(key, "district")) return ci_equal(P[i].district, val);
    if (!strcmp(key, "club"))     return has_club(&P[i], val);
    int f = find_field(key);
    if (f >= 0)                   return ci_equal(P[i].extra[f], val);
    return 0;
}

/* ===================================================================
 *  7. saving / loading (plain text file)
 *       P|name|branch|floor|state|district|club1,club2
 *       E|u|v|strength|manual
 * =================================================================== */
static void save_data(void)
{
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s.tmp", datafile);
    FILE* f = fopen(tmp, "w");
    if (!f) return;
    for (int k = 0; k < nf; k++) fprintf(f, "F|%s|%d\n", F[k].name, F[k].weight);
    for (int i = 0; i < n; i++)
    {
        fprintf(f, "P|%s|%s|%s|%s|%s|", P[i].name, P[i].branch, P[i].floor,
                P[i].state, P[i].district);
        for (int k = 0; k < P[i].nclubs; k++)
            fprintf(f, "%s%s", k ? "," : "", P[i].club[k]);
        for (int k = 0; k < nf; k++) fprintf(f, "|%s", P[i].extra[k]);
        fprintf(f, "\n");
    }
    for (int u = 0; u < n; u++)
        for (Node* t = G[u]; t != NULL; t = t->next)
            if (u < t->nbr) fprintf(f, "E|%d|%d|%d|%d\n", u, t->nbr, t->time, t->manual);
    for (int i = 0; i < n; i++)                   /* Z|person|flag */
        if (P[i].flag) fprintf(f, "Z|%d|%d\n", i, P[i].flag);
    for (int g = 0; g < ngr; g++)                 /* G|name|weight|id,id,id */
    {
        fprintf(f, "G|%s|%d|", GR[g].name, GR[g].weight);
        for (int k = 0; k < GR[g].nm; k++) fprintf(f, "%s%d", k ? "," : "", GR[g].m[k]);
        fprintf(f, "\n");
    }
    fclose(f);
#ifdef _WIN32
    remove(datafile);
#endif
    rename(tmp, datafile);
}

static void load_data(void)
{
    FILE* f = fopen(datafile, "r");
    if (!f) return;
    char line[LINE_LEN], *tok[24];
    while (fgets(line, sizeof(line), f))
    {
        line[strcspn(line, "\r\n")] = '\0';
        int nt = split_bar(line, tok, 24);
        if (tok[0][0] == 'F' && nt >= 3 && nf < MAX_FIELDS)
        {
            copy_field(F[nf].name, tok[1], FIELD_LEN);
            F[nf++].weight = atoi(tok[2]);
        }
        else if (tok[0][0] == 'P' && nt >= 7)
        {
            int i = create_person(tok[1]);
            copy_field(P[i].branch, tok[2], FIELD_LEN);
            copy_field(P[i].floor, tok[3], FIELD_LEN);
            copy_field(P[i].state, tok[4], FIELD_LEN);
            copy_field(P[i].district, tok[5], FIELD_LEN);
            set_clubs(&P[i], tok[6]);
            for (int k = 0; k < nf && 7 + k < nt; k++) copy_field(P[i].extra[k], tok[7 + k], FIELD_LEN);
        }
        else if (tok[0][0] == 'E' && nt >= 5)
        {
            int u = atoi(tok[1]), v = atoi(tok[2]);
            if (u >= 0 && v >= 0 && u < n && v < n && u != v)
                add_edge(u, v, atoi(tok[3]), atoi(tok[4]));
        }
        else if (tok[0][0] == 'Z' && nt >= 3)
        {
            int i = atoi(tok[1]), fl = atoi(tok[2]);
            if (i >= 0 && i < n && (fl == FLAG_SUSPECT || fl == FLAG_SAFE)) P[i].flag = fl;
        }
        else if (tok[0][0] == 'G' && nt >= 3 && ngr < MAX_GANGS)
        {
            Gang* g = &GR[ngr++];
            copy_field(g->name, tok[1], FIELD_LEN);
            g->weight = atoi(tok[2]);
            g->nm = 0;
            for (char* q = nt >= 4 ? tok[3] : ""; *q && g->nm < MAX_GANG_MEMBERS; )
            {
                int id = atoi(q);
                if (id >= 0 && id < n) g->m[g->nm++] = id;
                q = strchr(q, ',');
                if (!q) break;
                q++;
            }
        }
    }
    fclose(f);
}

/* ===================================================================
 *  8. sample data (for quick testing)
 * =================================================================== */
static void load_sample(void)
{
    /* name, branch, floor, state, district, clubs */
    const char* S[][6] = {
        {"Vismaya", "BT",  "MLH 3", "Kerala",      "Kozhikode",       "Dance Club, Music Club"},
        {"Gayathri","BT",  "MLH 3", "Kerala",      "Malappuram",      "Dance Club"},
        {"Rana",    "CSE", "MLH 2", "Maharashtra", "Pune",            "Coding Club, Photography"},
        {"Anu",     "CSE", "MLH 2", "Kerala",      "Kozhikode",       "Coding Club"},
        {"Midhun",  "ECE", "MLH 1", "Kerala",      "Thrissur",        "Robotics"},
        {"Sneha",   "BT",  "LH2",   "Tamil Nadu",  "Chennai",         "Music Club"},
        {"Arjun",   "CSE", "MLH 2", "Karnataka",   "Mysore",          "Robotics, Coding Club"},
        {"Fathima", "ECE", "MLH 1", "Kerala",      "Kozhikode",       "Photography"},
        {"Kiran",   "ME",  "MLH 5", "Karnataka",   "Bangalore Urban", "NSS"},
        {"Devika",  "CSE", "LH1",   "Kerala",      "Palakkad",        "Dance Club"},
        {"Joel",    "EEE", "MLH 3", "Kerala",      "Ernakulam",       ""},
        {"Nila",    "BT",  "MLH 3", "Kerala",      "Kozhikode",       "Photography"},
    };
    int m = (int)(sizeof(S) / sizeof(S[0]));
    int added[16], na = 0;
    for (int k = 0; k < m; k++)
    {
        if (find_person(S[k][0]) != -1) continue;          /* keep existing people */
        int i = create_person(S[k][0]);
        copy_field(P[i].branch, S[k][1], FIELD_LEN);
        copy_field(P[i].floor, S[k][2], FIELD_LEN);
        copy_field(P[i].state, S[k][3], FIELD_LEN);
        copy_field(P[i].district, S[k][4], FIELD_LEN);
        set_clubs(&P[i], S[k][5]);
        if (na < 16) added[na++] = i;
    }
    for (int k = 0; k < na; k++) auto_link_person(added[k]);

    /* explicit friendships (manual) override the auto edges */
    const char* E[][2] = {{"Vismaya","Gayathri"},{"Gayathri","Rana"},{"Rana","Anu"},{"Anu","Midhun"},
                          {"Vismaya","Sneha"},{"Sneha","Arjun"},{"Arjun","Anu"},{"Midhun","Fathima"},
                          {"Rana","Devika"},{"Kiran","Joel"}};
    int w[] = {100, 80, 60, 40, 90, 30, 70, 50, 20, 85};
    for (int k = 0; k < 10; k++)
    {
        int a = find_person(E[k][0]), b = find_person(E[k][1]);
        if (a >= 0 && b >= 0 && find_edge(G[a], b) == NULL) add_edge(a, b, w[k], 1);
        else if (a >= 0 && b >= 0 && !find_edge(G[a], b)->manual) add_edge(a, b, w[k], 1);
    }
    save_data();
}

/* ===================================================================
 *  9. TERMINAL MENU  (text version of every function)
 * =================================================================== */
static void read_line(const char* prompt, char* buf, int size)
{
    if (prompt) { printf("%s", prompt); fflush(stdout); }
    if (fgets(buf, size, stdin) == NULL) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static int read_int(const char* prompt, int* out)
{
    char buf[64], *end;
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return 0;
    long v = strtol(buf, &end, 10);
    if (*end != '\0') return 0;
    *out = (int)v;
    return 1;
}

static int ask_yes_no(const char* prompt)
{
    char buf[16];
    read_line(prompt, buf, sizeof(buf));
    return (buf[0] == 'y' || buf[0] == 'Y');
}

static void print_person_line(int i)
{
    printf("%s  [branch %s | floor %s | state %s | district %s | clubs ",
           P[i].name, dash(P[i].branch), dash(P[i].floor), dash(P[i].state), dash(P[i].district));
    if (P[i].nclubs == 0) printf("-");
    for (int k = 0; k < P[i].nclubs; k++) printf("%s%s", k ? ", " : "", P[i].club[k]);
    for (int k = 0; k < nf; k++)
        if (P[i].extra[k][0]) printf(" | %s %s", F[k].name, P[i].extra[k]);
    printf("]");
}

/* ask every optional parameter (Enter = keep / skip), then auto-connect */
static void prompt_details(int i)
{
    char buf[LINE_LEN];
    read_line("  Branch   (Enter to skip): ", buf, sizeof(buf));
    if (buf[0]) copy_field(P[i].branch, buf, FIELD_LEN);
    read_line("  Floor    (Enter to skip, e.g. MLH 3 / LH1): ", buf, sizeof(buf));
    if (buf[0]) copy_field(P[i].floor, buf, FIELD_LEN);
    read_line("  State    (Enter to skip): ", buf, sizeof(buf));
    if (buf[0]) copy_field(P[i].state, buf, FIELD_LEN);
    read_line("  District (Enter to skip): ", buf, sizeof(buf));
    if (buf[0]) copy_field(P[i].district, buf, FIELD_LEN);
    read_line("  Clubs, comma separated, max 5 (Enter to skip): ", buf, sizeof(buf));
    if (buf[0]) set_clubs(&P[i], buf);
    for (int k = 0; k < nf; k++)                    /* user-added fields */
    {
        char q[160];
        snprintf(q, sizeof(q), "  %.60s (auto edge %d, Enter to skip): ", F[k].name, F[k].weight);
        read_line(q, buf, sizeof(buf));
        if (buf[0]) copy_field(P[i].extra[k], buf, FIELD_LEN);
    }

    int made = auto_link_person(i);
    if (made)
        printf("  Auto-connected %s with %d people (district=%d, branch/floor=%d, club=%d).\n",
               P[i].name, made, W_DISTRICT, W_BRANCH_FLOOR, W_CLUB);
    save_data();
}

/* find a person; if missing, create it and offer to add details */
static int get_or_create(const char* name)
{
    int i = find_person(name);
    if (i != -1) return i;
    i = create_person(name);
    printf("  '%s' was not in the graph -> added.\n", P[i].name);
    char q[160];
    snprintf(q, sizeof(q), "  Add details for %s? (y/n): ", P[i].name);
    if (ask_yes_no(q)) prompt_details(i);
    else { auto_link_person(i); save_data(); }
    return i;
}

static int select_person(const char* prompt)
{
    char name[NAME_LEN];
    read_line(prompt, name, sizeof(name));
    trim(name);
    if (!name[0]) { printf("No name entered.\n"); return -1; }
    int i = find_person(name);
    if (i == -1) printf("Person '%s' not found.\n", name);
    return i;
}

/* 1. Add Person */
static void cli_add_person(void)
{
    char name[NAME_LEN];
    read_line("Name: ", name, sizeof(name));
    trim(name);
    if (!name[0]) { printf("No name entered.\n"); return; }
    int i = find_person(name);
    if (i != -1)
    {
        printf("'%s' already exists.\n", P[i].name);
        if (!ask_yes_no("Update details? (y/n): ")) return;
    }
    else i = create_person(name);
    prompt_details(i);
    printf("Saved: "); print_person_line(i); printf("\n");
}

/* 2. Add Edge  "A B 80" or "A B"   - loops until blank / 0 / exit */
static void cli_add_edge(void)
{
    printf("Enter edges as 'Name1 Name2 [strength 1-100]'. Blank line, 0 or 'exit' to go back.\n");
    while (1)
    {
        char line[200], a[NAME_LEN], b[NAME_LEN], c[NAME_LEN];
        read_line("Edge> ", line, sizeof(line));
        int cnt = sscanf(line, "%59s %59s %59s", a, b, c);
        if (cnt < 1 || strcmp(a, "0") == 0 || ci_equal(a, "exit")) break;
        if (cnt < 2) { printf("Need at least two names.\n"); continue; }

        int w = DEFAULT_W;
        if (cnt == 3)
        {
            char* end;
            long v = strtol(c, &end, 10);
            if (*end != '\0' || v < 1 || v > MAX_W)
            {
                printf("Strength must be a number from 1 to %d.\n", MAX_W);
                continue;
            }
            w = (int)v;
        }
        if (ci_equal(a, b)) { printf("A person cannot be connected to themselves.\n"); continue; }

        int u = get_or_create(a);
        int v = get_or_create(b);
        if (add_edge(u, v, w, 1))
            printf("Edge added: %s <-> %s (strength %d%s)\n", P[u].name, P[v].name, w,
                   cnt == 3 ? "" : ", default");
        else
            printf("Edge existed; strength updated to %d.\n", w);
        save_data();
    }
}

static void print_tree(int* parent, int* dist, int u, int depth)
{
    for (int i = 0; i < n; i++)
        if (parent[i] == u)
        {
            for (int k = 0; k < depth; k++) printf("    ");
            Node* e = find_edge(G[u], i);
            printf("+-- %s  (strength %d, total cost %d)\n", P[i].name, e ? e->time : 0, dist[i]);
            print_tree(parent, dist, i, depth + 1);
        }
}

/* 3. Shortest-Path Tree */
static void cli_tree(void)
{
    int s = select_person("Person: ");
    if (s == -1) return;
    int* dist = (int*)malloc(n * sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    dijkstra(s, dist, parent);

    printf("\nShortest-path tree rooted at %s (edge cost = %d - strength):\n%s\n",
           P[s].name, COST_BASE, P[s].name);
    print_tree(parent, dist, s, 1);
    int any = 0;
    for (int i = 0; i < n; i++)
        if (dist[i] == INF) { printf("%s%s", any ? ", " : "\nNot reachable: ", P[i].name); any = 1; }
    if (any) printf("\n");
    free(dist); free(parent);
}

/* 4. View Connections */
static void cli_connections(void)
{
    int s = select_person("Person: ");
    if (s == -1) return;
    int* dist = (int*)malloc(n * sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    bfs(s, dist, parent);

    printf("\n--- Direct connections of %s ---\n", P[s].name);
    int cnt = 0;
    for (Node* t = G[s]; t != NULL; t = t->next)
    { printf("  %s  (strength %d)\n", P[t->nbr].name, t->time); cnt++; }
    if (!cnt) printf("  none\n");

    printf("\n--- Indirect connections (fewest hops) ---\n");
    cnt = 0;
    for (int i = 0; i < n; i++)
        if (i != s && dist[i] > 1)
        {
            printf("  %s  [%d hops]: ", P[i].name, dist[i]);
            print_path(parent, i);
            printf("\n");
            cnt++;
        }
    if (!cnt) printf("  none\n");

    printf("\n--- Probable connections (share a parameter, not directly connected) ---\n");
    cnt = 0;
    for (int i = 0; i < n; i++)
    {
        const char* why[5 + MAX_FIELDS];
        if (i == s || find_edge(G[s], i) != NULL) continue;
        int c = reason_list(s, i, why);
        if (c)
        {
            printf("  %s  (", P[i].name);
            for (int k = 0; k < c; k++) printf("%s%s", k ? ", " : "", why[k]);
            printf(")\n");
            cnt++;
        }
    }
    if (!cnt) printf("  none\n");
    free(dist); free(parent);
}

/* 5. Top 10 probable sources */
static void cli_top(void)
{
    int s = select_person("Person: ");
    if (s == -1) return;
    int* dist = (int*)malloc(n * sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    int* picked = (int*)calloc(n, sizeof(int));
    dijkstra(s, dist, parent);

    printf("\nMost probable sources for %s (lower cost = stronger link):\n", P[s].name);
    int shown = 0;
    while (shown < TOP_K)
    {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (i != s && !picked[i] && dist[i] < INF && (best == -1 || dist[i] < dist[best]))
                best = i;
        if (best == -1) break;
        picked[best] = 1;
        shown++;
        int hops = path_hops(parent, best);
        printf("%2d. %s  (cost %d, %d hop%s, total strength %d)\n    Path: ",
               shown, P[best].name, dist[best], hops, hops == 1 ? "" : "s",
               hops * COST_BASE - dist[best]);
        print_path(parent, best);
        printf("\n");
    }
    if (shown == 0) printf("  No one is connected to %s.\n", P[s].name);
    else if (shown < TOP_K) printf("\nOnly %d source%s available.\n", shown, shown == 1 ? "" : "s");
    free(dist); free(parent); free(picked);
}

/* 6. Filter by parameter */
static void cli_filter(void)
{
    static const char* keys[] = {"branch", "floor", "state", "district", "club"};
    int t;
    printf("Parameter:  1. Branch  2. Floor  3. State  4. District  5. Club");
    for (int k = 0; k < nf; k++) printf("  %d. %s", 6 + k, F[k].name);
    printf("\n");
    if (!read_int("Choice: ", &t) || t < 1 || t > 5 + nf) { printf("Invalid choice.\n"); return; }
    char val[FIELD_LEN];
    read_line("Value: ", val, sizeof(val));
    trim(val);
    const char* key = (t <= 5) ? keys[t - 1] : F[t - 6].name;

    int count = 0;
    printf("\nPeople with %s = %s:\n", key, val);
    for (int i = 0; i < n; i++)
    {
        if (!matches_param(i, key, val)) continue;
        count++;
        printf("  "); print_person_line(i); printf("\n      friends in this group: ");
        int any = 0;
        for (Node* x = G[i]; x != NULL; x = x->next)
            if (matches_param(x->nbr, key, val)) { printf("%s(%d) ", P[x->nbr].name, x->time); any = 1; }
        if (!any) printf("none");
        printf("\n");
    }
    if (!count) printf("  No matches.\n"); else printf("Total: %d\n", count);
}

/* 7. Shortest path between two people */
static void cli_path_between(void)
{
    int a = select_person("From person: ");
    if (a == -1) return;
    int b = select_person("To person:   ");
    if (b == -1) return;
    if (a == b) { printf("Same person selected.\n"); return; }
    int* dist = (int*)malloc(n * sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    dijkstra(a, dist, parent);
    if (dist[b] == INF) printf("No path between %s and %s.\n", P[a].name, P[b].name);
    else
    {
        int hops = path_hops(parent, b);
        printf("\nStrongest path: ");
        print_path(parent, b);
        printf("\nHops: %d, total cost: %d, total strength: %d\n", hops, dist[b], hops * COST_BASE - dist[b]);
    }
    free(dist); free(parent);
}

/* 8. prngraph (BFS_DFS file) - whole graph */
static void cli_prngraph(void)
{
    if (n == 0) { printf("Graph is empty.\n"); return; }
    for (int i = 0; i < n; i++)
    {
        printf("%s -> ", P[i].name);
        for (Node* t = G[i]; t != NULL; t = t->next)
            printf("%s(%d%s) ", P[t->nbr].name, t->time, t->manual ? "" : "*");
        printf("\n");
    }
    printf("(* = automatic edge)\n");
}

/* 10. Extra fields: add / set auto weight / delete */
static void cli_fields(void)
{
    for (;;)
    {
        int t, k, w = 0;
        const char* err;
        printf("\nExtra fields (people sharing a value get an auto edge; weight 0 = no edge):\n");
        if (nf == 0) printf("  (none yet)\n");
        for (k = 0; k < nf; k++) printf("  %d. %s   auto weight %d\n", k + 1, F[k].name, F[k].weight);
        printf(" 1. Add field   2. Set auto weight   3. Delete field   0. Back\n");
        if (!read_int("Choice: ", &t) || t == 0) return;
        if (t == 1)
        {
            char name[FIELD_LEN];
            read_line("Field name: ", name, sizeof(name));
            read_int("Auto edge weight 0-100 (Enter = 0, no edge): ", &w);
            err = add_field(name, w);
            if (err) printf("%s\n", err); else { save_data(); printf("Field added.\n"); }
        }
        else if (t == 2 || t == 3)
        {
            if (nf == 0)                                       { printf("No fields yet.\n"); continue; }
            if (!read_int("Field number: ", &k) || k < 1 || k > nf) { printf("Invalid field.\n"); continue; }
            k--;
            if (t == 2)
            {
                read_int("New auto weight 0-100 (Enter = 0): ", &w);
                err = set_field_weight(k, w);
                if (err) printf("%s\n", err); else { save_data(); printf("Weight set; auto edges recalculated.\n"); }
            }
            else if (ask_yes_no("Delete this field, its values and its auto edges? (y/n): "))
            { delete_field(k); save_data(); printf("Field deleted.\n"); }
        }
        else printf("Invalid choice.\n");
    }
}

static void cli_menu(void)
{
    int choice;
    for (;;)
    {
        printf("\n========== GOSSIP TRACKER ==========\n");
        printf(" 1. Add Person\n 2. Add Edge  (Name1 Name2 [strength])\n 3. Shortest-Path Tree\n");
        printf(" 4. View Connections\n 5. Top 10 Probable Sources\n 6. Filter by Parameter\n");
        printf(" 7. Shortest Path Between Two People\n 8. Show Whole Graph\n 9. Load Sample Data\n10. Manage Extra Fields\n 0. Exit\n");
        if (!read_int("Choice: ", &choice)) { if (feof(stdin)) break; printf("Invalid choice.\n"); continue; }
        if (choice == 0) break;
        if (n == 0 && choice != 1 && choice != 2 && choice != 8 && choice != 9 && choice != 10)
        { printf("Graph is empty. Add people first (or option 9).\n"); continue; }
        switch (choice)
        {
            case 1: cli_add_person();   break;
            case 2: cli_add_edge();     break;
            case 3: cli_tree();         break;
            case 4: cli_connections();  break;
            case 5: cli_top();          break;
            case 6: cli_filter();       break;
            case 7: cli_path_between(); break;
            case 8: cli_prngraph();     break;
            case 9: load_sample(); printf("Sample data loaded.\n"); break;
            case 10: cli_fields();      break;
            default: printf("Invalid choice.\n");
        }
    }
}

/* ===================================================================
 *  10. API MODE  (used by the web frontend through server.py)
 *      request : COMMAND|arg|arg|...      (one line)
 *      response: one line of JSON
 * =================================================================== */
#define A(k) (a[k] ? a[k] : "")

static void jstr(const char* s)
{
    putchar('"');
    for (; *s; s++)
    {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') { putchar('\\'); putchar(c); }
        else if (c < 32) putchar(' ');
        else putchar(c);
    }
    putchar('"');
}

static void jerr(const char* msg)
{
    printf("{\"ok\":false,\"error\":");
    jstr(msg);
    printf("}\n");
}

static int degree(int i)
{
    int d = 0;
    for (Node* t = G[i]; t != NULL; t = t->next) d++;
    return d;
}

static void jperson(int i, int with_degree)
{
    printf("{\"id\":%d,\"name\":", i);          jstr(P[i].name);
    printf(",\"branch\":");                     jstr(P[i].branch);
    printf(",\"floor\":");                      jstr(P[i].floor);
    printf(",\"state\":");                      jstr(P[i].state);
    printf(",\"district\":");                   jstr(P[i].district);
    printf(",\"clubs\":[");
    for (int k = 0; k < P[i].nclubs; k++) { if (k) putchar(','); jstr(P[i].club[k]); }
    putchar(']');
    printf(",\"extra\":[");
    for (int k = 0; k < nf; k++) { if (k) putchar(','); jstr(P[i].extra[k]); }
    putchar(']');
    printf(",\"flag\":%d", P[i].flag);
    if (with_degree) printf(",\"degree\":%d", degree(i));
    putchar('}');
}

static void jedge(int u, Node* t)
{
    printf("{\"u\":%d,\"v\":%d,\"w\":%d,\"manual\":%d}", u, t->nbr, t->time, t->manual);
}

static void jarray(const int* v, int len)
{
    putchar('[');
    for (int k = 0; k < len; k++) printf("%s%d", k ? "," : "", v[k]);
    putchar(']');
}

static int arg_id(const char* s)
{
    char* e;
    if (!s[0]) return -1;
    long v = strtol(s, &e, 10);
    if (*e != '\0' || v < 0 || v >= n) return -1;
    return (int)v;
}

static void jfields(void)
{
    printf("\"fields\":[");
    for (int k = 0; k < nf; k++)
    {
        printf("%s{\"name\":", k ? "," : "");
        jstr(F[k].name);
        printf(",\"weight\":%d}", F[k].weight);
    }
    putchar(']');
}

/* GRAPH : everything (used to draw the graph) */
static void api_graph(void)
{
    printf("{\"ok\":true,");
    jfields();
    printf(",\"people\":[");
    for (int i = 0; i < n; i++) { if (i) putchar(','); jperson(i, 1); }
    printf("],\"edges\":[");
    int first = 1;
    for (int u = 0; u < n; u++)
        for (Node* t = G[u]; t != NULL; t = t->next)
            if (u < t->nbr) { if (!first) putchar(','); first = 0; jedge(u, t); }
    printf("]}\n");
}

/* VERTICES|query : vertex list in BFS traversal order, filtered by query */
static void api_vertices(char** a)
{
    int* order = (int*)malloc((n + 1) * sizeof(int));
    bfs_all(order);
    printf("{\"ok\":true,\"people\":[");
    int first = 1;
    for (int k = 0; k < n; k++)
    {
        int i = order[k];
        if (!person_matches(i, A(0))) continue;
        if (!first) putchar(',');
        first = 0;
        jperson(i, 1);
    }
    printf("]}\n");
    free(order);
}

/* EDGES|query : parse every adjacency list, keep edges matching the query */
static void api_edges(char** a)
{
    printf("{\"ok\":true,\"edges\":[");
    int first = 1;
    for (int u = 0; u < n; u++)
        for (Node* t = G[u]; t != NULL; t = t->next)
        {
            if (u >= t->nbr) continue;
            char wbuf[16];
            snprintf(wbuf, sizeof(wbuf), "%d", t->time);
            if (!(ci_contains(P[u].name, A(0)) || ci_contains(P[t->nbr].name, A(0)) ||
                  strcmp(wbuf, A(0)) == 0)) continue;
            if (!first) putchar(',');
            first = 0;
            jedge(u, t);
        }
    printf("]}\n");
}

/* SAVE_PERSON|id|name|branch|floor|state|district|clubs
 *   id empty -> find by name or create (blank fields keep old values)
 *   id given -> edit that person (rename allowed, every field overwritten) */
static void api_save_person(char** a)
{
    char name[NAME_LEN];
    copy_field(name, A(1), NAME_LEN);
    if (!name[0]) { jerr("Name is required"); return; }

    int id = A(0)[0] ? atoi(A(0)) : -1, created = 0, merge = 0;
    if (id < 0)
    {
        id = find_person(name);
        if (id < 0) { id = create_person(name); created = 1; }
        else merge = 1;
    }
    else
    {
        if (id >= n) { jerr("Unknown person"); return; }
        int other = find_person(name);
        if (other != -1 && other != id) { jerr("Another person already has that name"); return; }
        copy_field(P[id].name, name, NAME_LEN);
    }
    if (!merge || A(2)[0]) copy_field(P[id].branch,   A(2), FIELD_LEN);
    if (!merge || A(3)[0]) copy_field(P[id].floor,    A(3), FIELD_LEN);
    if (!merge || A(4)[0]) copy_field(P[id].state,    A(4), FIELD_LEN);
    if (!merge || A(5)[0]) copy_field(P[id].district, A(5), FIELD_LEN);
    if (!merge || A(6)[0]) set_clubs(&P[id], A(6));

    for (int k = 0; k < nf; k++)
        if (!merge || A(7 + k)[0]) copy_field(P[id].extra[k], A(7 + k), FIELD_LEN);

    if (!merge || A(7 + nf)[0])                   /* optional flag: 1 suspect, 2 safe, "" none */
        P[id].flag = (A(7 + nf)[0] == '1') ? FLAG_SUSPECT : (A(7 + nf)[0] == '2') ? FLAG_SAFE : FLAG_NONE;

    int made = auto_link_person(id);
    save_data();
    printf("{\"ok\":true,\"id\":%d,\"created\":%d,\"auto\":%d}\n", id, created, made);
}

/* ADD_FIELD|name|weight  (weight empty = 0 = no automatic edges) */
static int weight_arg(const char* s, int* w)
{
    char* e;
    if (!s[0]) { *w = 0; return 1; }
    long x = strtol(s, &e, 10);
    if (*e != '\0' || x < 0 || x > MAX_W) return 0;
    *w = (int)x;
    return 1;
}

static int field_arg(const char* s)
{
    char* e;
    long v = s[0] ? strtol(s, &e, 10) : -1;
    return (s[0] && *e == '\0' && v >= 0 && v < nf) ? (int)v : -1;
}

static void api_add_field(char** a)
{
    int w;
    if (!weight_arg(A(1), &w)) { jerr(MSG_WEIGHT); return; }
    const char* err = add_field(A(0), w);
    if (err) { jerr(err); return; }
    save_data();
    printf("{\"ok\":true}\n");
}

/* SET_WEIGHT|fieldIndex|weight : change the auto weight, auto edges are recalculated */
static void api_set_weight(char** a)
{
    int k = field_arg(A(0)), w;
    if (k < 0)                       { jerr("Unknown field"); return; }
    if (!weight_arg(A(1), &w))       { jerr(MSG_WEIGHT); return; }
    set_field_weight(k, w);
    save_data();
    printf("{\"ok\":true}\n");
}

/* DELETE_FIELD|fieldIndex */
static void api_delete_field(char** a)
{
    int k = field_arg(A(0));
    if (k < 0) { jerr("Unknown field"); return; }
    delete_field(k);
    save_data();
    printf("{\"ok\":true}\n");
}

/* DELETE_PERSON|id */
static void api_delete_person(char** a)
{
    int id = arg_id(A(0));
    if (id < 0) { jerr("Unknown person"); return; }
    delete_person(id);
    save_data();
    printf("{\"ok\":true}\n");
}

/* ADD_EDGE|idA|idB|strength   (strength empty -> DEFAULT_W; existing edge is updated) */
static void api_add_edge(char** a)
{
    int u = arg_id(A(0)), v = arg_id(A(1));
    if (u < 0 || v < 0) { jerr("Unknown person"); return; }
    if (u == v) { jerr("A person cannot be connected to themselves"); return; }
    int w = DEFAULT_W;
    if (A(2)[0])
    {
        char* e;
        long x = strtol(A(2), &e, 10);
        if (*e != '\0' || x < 1 || x > MAX_W) { jerr("Strength must be a number from 1 to 100"); return; }
        w = (int)x;
    }
    int created = add_edge(u, v, w, 1);
    save_data();
    printf("{\"ok\":true,\"created\":%d,\"w\":%d}\n", created, w);
}

/* DELETE_EDGE|idA|idB */
static void api_delete_edge(char** a)
{
    int u = arg_id(A(0)), v = arg_id(A(1));
    if (u < 0 || v < 0 || find_edge(G[u], v) == NULL) { jerr("No such edge"); return; }
    delete_edge(u, v);
    save_data();
    printf("{\"ok\":true}\n");
}

/* Manual edges are confirmed friendships, auto edges are only guesses.
 * Every route search therefore runs twice: manual edges only (preferred), and all edges.
 * A person is reached through auto edges only when no manual route exists. */

/* the reasons behind an auto edge, as a JSON array of "kind: value" (mirrors auto_weight) */
static void jwhy(int i, int j)
{
    char b[2 * FIELD_LEN + 16];
    int c = 0;
    putchar('[');
#define WHY(...) do { snprintf(b, sizeof(b), __VA_ARGS__); if (c++) putchar(','); jstr(b); } while (0)
    if (same_district(i, j)) WHY("district: %.47s", P[i].district);
    if (same_branch(i, j))   WHY("branch: %.47s", P[i].branch);
    if (same_floor(i, j))    WHY("floor: %.47s", P[i].floor);
    for (int k = 0; k < P[i].nclubs; k++)
        if (has_club(&P[j], P[i].club[k])) WHY("club: %.47s", P[i].club[k]);
    for (int k = 0; k < nf; k++)
        if (F[k].weight > 0 && same_extra(i, j, k)) WHY("%.47s: %.47s", F[k].name, P[i].extra[k]);
#undef WHY
    putchar(']');
}

/* one route as JSON: path, strength of each edge, manual flag of each edge, search cost, hops,
 * strength = sum of the real edge strengths (the search cost can be discounted by Suspect flags) */
static void jroute(const int* parent, const int* dist, int t, int* path)
{
    int hops = path_hops((int*)parent, t), len = path_array((int*)parent, t, path), sum = 0;
    printf("{\"path\":");
    jarray(path, len);
    printf(",\"weights\":[");
    for (int k = 0; k + 1 < len; k++)
    {
        Node* e = find_edge(G[path[k]], path[k + 1]);
        printf("%s%d", k ? "," : "", e ? e->time : 0);
        sum += e ? e->time : 0;
    }
    printf("],\"manual\":[");
    for (int k = 0; k + 1 < len; k++)
    {
        Node* e = find_edge(G[path[k]], path[k + 1]);
        printf("%s%d", k ? "," : "", e ? e->manual : 0);
    }
    printf("],\"why\":[");                       /* what makes each auto edge auto (empty for manual) */
    for (int k = 0; k + 1 < len; k++)
    {
        Node* e = find_edge(G[path[k]], path[k + 1]);
        printf("%s", k ? "," : "");
        if (e && !e->manual) jwhy(path[k], path[k + 1]); else printf("[]");
    }
    printf("],\"cost\":%d,\"hops\":%d,\"strength\":%d}", dist[t], hops, sum);
}

/* two searches: manual edges only (confirmed) and all edges (auto allowed).
 * with "ignore auto edges" switched on, both are the manual-only search. */
static void run_both(int s, int* dm, int* pm, int* df, int* pf, Opts* o)
{
    int om = o->only_manual;
    o->only_manual = 1;  dijkstra_opt(s, dm, pm, o);
    o->only_manual = om;
    if (om) { memcpy(df, dm, n * sizeof(int)); memcpy(pf, pm, n * sizeof(int)); }
    else dijkstra_opt(s, df, pf, o);
}

/* TREE|id|opts : Dijkstra from the person (manual edges first), parent[] gives the shortest-path tree.
 * "confirmed":0 = this person is only reachable through auto edges */
static void api_tree(char** a)
{
    int s = arg_id(A(0));
    if (s < 0) { jerr("Unknown person"); return; }
    int* dm = (int*)malloc(n * sizeof(int));
    int* pm = (int*)malloc(n * sizeof(int));
    int* df = (int*)malloc(n * sizeof(int));
    int* pf = (int*)malloc(n * sizeof(int));
    Opts o;
    parse_opts(A(1), &o, s, -1);
    run_both(s, dm, pm, df, pf, &o);

    printf("{\"ok\":true,\"root\":%d,\"nodes\":[", s);
    int first = 1;
    for (int i = 0; i < n; i++)
    {
        if (df[i] == INF) continue;
        int conf = dm[i] < INF;
        int par = conf ? pm[i] : pf[i];
        Node* e = (par >= 0) ? find_edge(G[par], i) : NULL;
        if (!first) putchar(',');
        first = 0;
        printf("{\"id\":%d,\"parent\":%d,\"w\":%d,\"cost\":%d,\"manual\":%d,\"confirmed\":%d}",
               i, par, e ? e->time : 0, conf ? dm[i] : df[i], e ? e->manual : 1, conf);
    }
    printf("],\"unreachable\":[");
    first = 1;
    for (int i = 0; i < n; i++)
        if (df[i] == INF && !o.banv[i] && !(o.susp_only && P[i].flag != FLAG_SUSPECT))
        { if (!first) putchar(','); first = 0; printf("%d", i); }
    printf("]}\n");
    free(dm); free(pm); free(df); free(pf); free(o.banv);
}

/* CONNECTIONS|id : direct, indirect (BFS paths) and probable connections */
static void api_connections(char** a)
{
    int s = arg_id(A(0));
    if (s < 0) { jerr("Unknown person"); return; }
    int* dist = (int*)malloc(n * sizeof(int));
    int* parent = (int*)malloc(n * sizeof(int));
    int* path = (int*)malloc(n * sizeof(int));
    bfs(s, dist, parent);

    printf("{\"ok\":true,\"id\":%d,\"direct\":[", s);
    int first = 1;
    for (Node* t = G[s]; t != NULL; t = t->next)
    {
        if (!first) putchar(',');
        first = 0;
        printf("{\"id\":%d,\"w\":%d,\"manual\":%d}", t->nbr, t->time, t->manual);
    }
    printf("],\"indirect\":[");
    first = 1;
    for (int i = 0; i < n; i++)
        if (i != s && dist[i] > 1)
        {
            int len = path_array(parent, i, path);
            if (!first) putchar(',');
            first = 0;
            printf("{\"id\":%d,\"hops\":%d,\"path\":", i, dist[i]);
            jarray(path, len);
            putchar('}');
        }
    printf("],\"probable\":[");
    first = 1;
    for (int i = 0; i < n; i++)
    {
        const char* why[5 + MAX_FIELDS];
        if (i == s || find_edge(G[s], i) != NULL) continue;
        int c = reason_list(s, i, why);
        if (!c) continue;
        if (!first) putchar(',');
        first = 0;
        printf("{\"id\":%d,\"reasons\":[", i);
        for (int k = 0; k < c; k++) { if (k) putchar(','); jstr(why[k]); }
        printf("]}");
    }
    printf("]}\n");
    free(dist); free(parent); free(path);
}

/* TOP|id|opts : up to TOP_K most probable sources (Dijkstra, cost = 200 - strength).
 * Manual routes are preferred; a person with no manual route is listed through auto edges
 * ("confirmed":0).  "alt" = a shorter route that uses auto edges, shown separately.
 * Flagged Suspects are listed FIRST (then everyone else); a suspect's cost counts /3, a Safe person's x3.
 * prob = share of 1/rank among the listed sources. */
static void api_top(char** a)
{
    int s = arg_id(A(0));
    if (s < 0) { jerr("Unknown person"); return; }
    int* dm = (int*)malloc(n * sizeof(int));
    int* pm = (int*)malloc(n * sizeof(int));
    int* df = (int*)malloc(n * sizeof(int));
    int* pf = (int*)malloc(n * sizeof(int));
    int* cost = (int*)malloc(n * sizeof(int));
    int* picked = (int*)calloc(n, sizeof(int));
    int* path = (int*)malloc(n * sizeof(int));
    int pick[TOP_K], cnt = 0;
    double inv = 0;
    Opts o;
    parse_opts(A(1), &o, s, -1);
    run_both(s, dm, pm, df, pf, &o);
    for (int i = 0; i < n; i++)
    {
        int c = dm[i] < INF ? dm[i] : df[i];
        if (c < INF && P[i].flag == FLAG_SAFE)         c *= 3;                 /* safe: ranked low   */
        if (c < INF && P[i].flag == FLAG_SUSPECT)      c = c / 3 > 0 ? c / 3 : 1; /* suspect: boosted */
        cost[i] = c;
    }

    while (cnt < TOP_K)
    {
        int best = -1;
        for (int i = 0; i < n; i++)
            if (i != s && !picked[i] && cost[i] < INF &&
                (best == -1 ||
                 (P[i].flag == FLAG_SUSPECT) > (P[best].flag == FLAG_SUSPECT) ||      /* suspects first */
                 ((P[i].flag == FLAG_SUSPECT) == (P[best].flag == FLAG_SUSPECT) && cost[i] < cost[best])))
                best = i;
        if (best == -1) break;
        picked[best] = 1;
        pick[cnt++] = best;
        inv += 1.0 / (cost[best] > 0 ? cost[best] : 1);
    }

    printf("{\"ok\":true,\"id\":%d,\"sources\":[", s);
    for (int k = 0; k < cnt; k++)
    {
        int i = pick[k], conf = dm[i] < INF;
        const int* par = conf ? pm : pf;
        const int* dd = conf ? dm : df;
        if (k) putchar(',');
        printf("{\"id\":%d,\"prob\":%.1f,\"confirmed\":%d,\"route\":", i,
               100.0 * (1.0 / (cost[i] > 0 ? cost[i] : 1)) / inv, conf);
        jroute(par, dd, i, path);
        printf(",\"alt\":");
        if (conf && df[i] < dm[i]) jroute(pf, df, i, path); else printf("null");
        putchar('}');
    }
    printf("]}\n");
    free(dm); free(pm); free(df); free(pf); free(cost); free(picked); free(path); free(o.banv);
}

/* PATH|idA|idB|opts : strongest path between two people.
 * "manual" = best route over manual edges only (confirmed).
 * "auto"   = route that uses auto edges: shown when it is shorter, or when no manual route exists */
static void api_path(char** a)
{
    int s = arg_id(A(0)), t = arg_id(A(1));
    if (s < 0 || t < 0) { jerr("Unknown person"); return; }
    if (s == t) { jerr("Choose two different people"); return; }
    int* dm = (int*)malloc(n * sizeof(int));
    int* pm = (int*)malloc(n * sizeof(int));
    int* df = (int*)malloc(n * sizeof(int));
    int* pf = (int*)malloc(n * sizeof(int));
    int* path = (int*)malloc(n * sizeof(int));
    Opts o;
    parse_opts(A(2), &o, s, t);
    run_both(s, dm, pm, df, pf, &o);

    if (df[t] == INF) printf("{\"ok\":true,\"found\":false}\n");
    else
    {
        printf("{\"ok\":true,\"found\":true,\"manual\":");
        if (dm[t] < INF) jroute(pm, dm, t, path); else printf("null");
        printf(",\"auto\":");
        if (!o.only_manual && (dm[t] == INF || df[t] < dm[t])) jroute(pf, df, t, path); else printf("null");
        printf("}\n");
    }
    free(dm); free(pm); free(df); free(pf); free(path); free(o.banv);
}

/* FILTER|key|value : everybody in that category + the edges among them */
static void api_filter(char** a)
{
    if (!valid_key(A(0))) { jerr("Unknown parameter"); return; }
    int* in = (int*)calloc(n + 1, sizeof(int));
    printf("{\"ok\":true,\"people\":[");
    int first = 1;
    for (int i = 0; i < n; i++)
    {
        if (!matches_param(i, A(0), A(1))) continue;
        in[i] = 1;
        if (!first) putchar(',');
        first = 0;
        jperson(i, 1);
    }
    printf("],\"edges\":[");
    first = 1;
    for (int u = 0; u < n; u++)
        for (Node* t = G[u]; t != NULL; t = t->next)
            if (u < t->nbr && in[u] && in[t->nbr]) { if (!first) putchar(','); first = 0; jedge(u, t); }
    printf("]}\n");
    free(in);
}

/* GANGS : list every gang */
static void api_gangs(void)
{
    printf("{\"ok\":true,\"gangs\":[");
    for (int g = 0; g < ngr; g++)
    {
        printf("%s{\"name\":", g ? "," : "");
        jstr(GR[g].name);
        printf(",\"weight\":%d,\"members\":", GR[g].weight);
        jarray(GR[g].m, GR[g].nm);
        putchar('}');
    }
    printf("]}\n");
}

/* GANG_SAVE|name|weight|id,id,id
 *   new name      -> create the gang
 *   existing name -> the member list becomes the given one (members can be added)
 *   every NEW member gets a manual edge (gang weight) to every other member.
 *   weight empty -> DEFAULT_W for a new gang, unchanged for an existing one
 *   a CHANGED weight is applied to every edge inside the gang                    */
static void api_gang_save(char** a)
{
    char name[FIELD_LEN];
    copy_field(name, A(0), FIELD_LEN);
    trim(name);
    if (!name[0]) { jerr("Gang name is required"); return; }
    int gi = -1;
    for (int g = 0; g < ngr; g++) if (ci_equal(GR[g].name, name)) gi = g;
    if (gi < 0 && ngr >= MAX_GANGS) { jerr("At most 50 gangs"); return; }
    int w = gi >= 0 ? GR[gi].weight : DEFAULT_W;
    if (A(1)[0])
    {
        char* e;
        long x = strtol(A(1), &e, 10);
        if (*e != '\0' || x < 1 || x > MAX_W) { jerr("Strength must be a number from 1 to 100"); return; }
        w = (int)x;
    }
    int ids[MAX_GANG_MEMBERS], ni = 0;
    for (const char* q = A(2); *q; )
    {
        char num[16]; int l = 0;
        while (q[l] && q[l] != ',' && l < 15) { num[l] = q[l]; l++; }
        num[l] = '\0';
        int id = arg_id(num);
        if (id < 0) { jerr("Unknown person in gang"); return; }
        int dup = 0;
        for (int k = 0; k < ni; k++) if (ids[k] == id) dup = 1;
        if (!dup)
        {
            if (ni >= MAX_GANG_MEMBERS) { jerr("Gang too big"); return; }
            ids[ni++] = id;
        }
        q = strchr(q, ',');
        if (!q) break;
        q++;
    }
    if (ni < 2) { jerr("A gang needs at least 2 members"); return; }
    int existing = gi >= 0;
    if (gi < 0)
    {
        gi = ngr++;
        copy_field(GR[gi].name, name, FIELD_LEN);
        GR[gi].nm = 0;
    }
    int created = 0, updated = 0;
    int regen = existing && w != GR[gi].weight;   /* gang strength changed -> every gang edge follows it */
    if (regen)
    {
        for (int x = 0; x < ni; x++)
            for (int y = x + 1; y < ni; y++)
            {
                if (add_edge(ids[x], ids[y], w, 1)) created++;
                else updated++;
            }
    }
    for (int x = 0; x < ni && !regen; x++)
    {
        int is_new = 1;
        for (int k = 0; k < GR[gi].nm; k++) if (GR[gi].m[k] == ids[x]) is_new = 0;
        if (!is_new) continue;
        for (int y = 0; y < ni; y++)
        {
            if (y == x) continue;
            int old_y = 0;                        /* pair of two NEW members is done once */
            for (int k = 0; k < GR[gi].nm; k++) if (GR[gi].m[k] == ids[y]) old_y = 1;
            if (!old_y && y < x) continue;
            if (add_edge(ids[x], ids[y], w, 1)) created++; else updated++;
        }
    }
    GR[gi].weight = w;
    GR[gi].nm = ni;
    memcpy(GR[gi].m, ids, sizeof(int) * ni);
    save_data();
    printf("{\"ok\":true,\"created\":%d,\"updated\":%d}\n", created, updated);
}

/* SUSPECTS|opts : the TOP_K primary suspects. Order of priority:
 *   1. people YOU flagged as Suspect
 *   2. most Suspect-flagged direct connections over MANUAL edges
 *   3. most Suspect-flagged direct connections over AUTO edges (least priority)
 *   4. total strength of those connections
 * Safe people are left out.  opts (manual / minw) decide which edges count. */
static void api_suspects(char** a)
{
    Opts o;
    parse_opts(A(0), &o, -1, -1);
    o.susp_only = 0;                              /* neighbours are counted, never filtered out */
    int* mc = (int*)calloc(n + 1, sizeof(int));   /* flagged neighbours over manual edges */
    int* ac = (int*)calloc(n + 1, sizeof(int));   /* flagged neighbours over auto edges   */
    int* sum = (int*)calloc(n + 1, sizeof(int));
    int* picked = (int*)calloc(n + 1, sizeof(int));
    for (int u = 0; u < n; u++)
        for (Node* t = G[u]; t != NULL; t = t->next)
            if (P[t->nbr].flag == FLAG_SUSPECT && opt_edge_ok(&o, u, t))
            {
                if (t->manual) mc[u]++; else ac[u]++;
                sum[u] += t->time;
            }

    printf("{\"ok\":true,\"suspects\":[");
    for (int k = 0, first = 1; k < TOP_K; k++)
    {
        int best = -1;
        for (int i = 0; i < n; i++)
        {
            if (picked[i] || P[i].flag == FLAG_SAFE) continue;
            if (P[i].flag != FLAG_SUSPECT && mc[i] + ac[i] == 0) continue;
            if (best == -1) { best = i; continue; }
            int si = P[i].flag == FLAG_SUSPECT, sb = P[best].flag == FLAG_SUSPECT;
            int better;
            if (si != sb)               better = si > sb;
            else if (mc[i] != mc[best]) better = mc[i] > mc[best];
            else if (ac[i] != ac[best]) better = ac[i] > ac[best];
            else                        better = sum[i] > sum[best];
            if (better) best = i;
        }
        if (best == -1) break;
        picked[best] = 1;
        if (!first) putchar(',');
        first = 0;
        printf("{\"id\":%d,\"self\":%d,\"flagged\":%d,\"manual\":%d,\"auto\":%d,\"degree\":%d,\"strength\":%d,\"with\":[",
               best, P[best].flag == FLAG_SUSPECT, mc[best] + ac[best], mc[best], ac[best], degree(best), sum[best]);
        int f2 = 1;
        for (Node* t = G[best]; t != NULL; t = t->next)
            if (P[t->nbr].flag == FLAG_SUSPECT && opt_edge_ok(&o, best, t))
            {
                if (!f2) putchar(',');
                f2 = 0;
                printf("{\"id\":%d,\"w\":%d,\"manual\":%d}", t->nbr, t->time, t->manual);
            }
        printf("]}");
    }
    printf("]}\n");
    free(mc); free(ac); free(sum); free(picked); free(o.banv);
}

/* EDGE_WHY|idA|idB : strength, type and (for an auto edge) the reasons behind it */
static void api_edge_why(char** a)
{
    int u = arg_id(A(0)), v = arg_id(A(1));
    Node* e = (u >= 0 && v >= 0) ? find_edge(G[u], v) : NULL;
    if (!e) { jerr("No such edge"); return; }
    printf("{\"ok\":true,\"w\":%d,\"manual\":%d,\"why\":", e->time, e->manual);
    jwhy(u, v);
    printf("}\n");
}

/* SET_FLAG|id|flag : 0 / empty = none, 1 = suspect, 2 = safe */
static void api_set_flag(char** a)
{
    int id = arg_id(A(0));
    if (id < 0) { jerr("Unknown person"); return; }
    P[id].flag = (A(1)[0] == '1') ? FLAG_SUSPECT : (A(1)[0] == '2') ? FLAG_SAFE : FLAG_NONE;
    save_data();
    printf("{\"ok\":true}\n");
}

/* GANG_DELETE|name : forget the gang (the edges stay) */
static void api_gang_delete(char** a)
{
    for (int g = 0; g < ngr; g++)
        if (ci_equal(GR[g].name, A(0)))
        {
            for (int k = g; k < ngr - 1; k++) GR[k] = GR[k + 1];
            ngr--;
            save_data();
            printf("{\"ok\":true}\n");
            return;
        }
    jerr("No such gang");
}

static void api_loop(void)
{
    char line[LINE_LEN];
    while (fgets(line, sizeof(line), stdin))
    {
        char* tok[24];
        line[strcspn(line, "\r\n")] = '\0';
        int nt = split_bar(line, tok, 23);
        for (int k = nt; k < 24; k++) tok[k] = NULL;
        char** a = tok + 1;
        const char* cmd = tok[0];

        if      (!strcmp(cmd, "GRAPH"))         api_graph();
        else if (!strcmp(cmd, "VERTICES"))      api_vertices(a);
        else if (!strcmp(cmd, "EDGES"))         api_edges(a);
        else if (!strcmp(cmd, "SAVE_PERSON"))   api_save_person(a);
        else if (!strcmp(cmd, "DELETE_PERSON")) api_delete_person(a);
        else if (!strcmp(cmd, "ADD_EDGE"))      api_add_edge(a);
        else if (!strcmp(cmd, "DELETE_EDGE"))   api_delete_edge(a);
        else if (!strcmp(cmd, "TREE"))          api_tree(a);
        else if (!strcmp(cmd, "CONNECTIONS"))   api_connections(a);
        else if (!strcmp(cmd, "TOP"))           api_top(a);
        else if (!strcmp(cmd, "PATH"))          api_path(a);
        else if (!strcmp(cmd, "FILTER"))        api_filter(a);
        else if (!strcmp(cmd, "ADD_FIELD"))     api_add_field(a);
        else if (!strcmp(cmd, "SET_WEIGHT"))    api_set_weight(a);
        else if (!strcmp(cmd, "DELETE_FIELD"))  api_delete_field(a);
        else if (!strcmp(cmd, "GANGS"))         api_gangs();
        else if (!strcmp(cmd, "GANG_SAVE"))     api_gang_save(a);
        else if (!strcmp(cmd, "GANG_DELETE"))   api_gang_delete(a);
        else if (!strcmp(cmd, "SET_FLAG"))      api_set_flag(a);
        else if (!strcmp(cmd, "SUSPECTS"))      api_suspects(a);
        else if (!strcmp(cmd, "EDGE_WHY"))      api_edge_why(a);
        else if (!strcmp(cmd, "SAMPLE"))        { load_sample(); printf("{\"ok\":true}\n"); }
        else                                    jerr("Unknown command");
        fflush(stdout);
    }
}

/* ===================================================================
 *  main
 * =================================================================== */
int main(int argc, char** argv)
{
    int api = 0;
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--api")) api = 1;
        else datafile = argv[i];
    }
    load_data();
    if (api) api_loop(); else cli_menu();
    freeGraph(G, n);
    free(P);
    return 0;
}

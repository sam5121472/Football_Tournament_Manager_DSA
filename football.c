/* Football Tournament Manager - DSA project (single file)

   Data structures:
     Array        : teams, players
     Linked list  : players of each team
     Hash table   : find a team by name
     BST          : search teams and list them A to Z
     Queue        : matches waiting to be played
     Stack        : played matches (history and undo)
     Max-heap     : points table and top scorers
     Binary tree  : knockout bracket

   We store array numbers (indexes) instead of pointers. 0 means "nothing".
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define LEN 30
#define MAXT 33          /* 32 teams, slot 0 is not used   */
#define MAXP 961         /* 960 players, slot 0 is not used */
#define MAXM 527         /* 496 league + 31 knockout        */
#define MAXG 30          /* goals by one team in one match  */
#define BUCKETS 31

typedef struct {
    char name[LEN];              /* empty name = removed team */
    int won, drawn, lost, gf, ga, points;
    int squad;                   /* first player (linked list) */
    int hashNext;                /* next team in same bucket   */
    int left, right;             /* BST children               */
} Team;

typedef struct {
    char name[LEN];
    int team;                    /* 0 = removed player */
    int jersey, goals;
    int next;                    /* next player of same team */
} Player;

typedef struct {
    int home, away;
    int homeGoals, awayGoals;
    int node;                    /* bracket position, 0 = league match */
    int winner;                  /* used in knockout only */
    int scorer[2][MAXG];
} Match;

/* Everything is in one struct, so save and load are very easy */
struct {
    Team team[MAXT];
    Player player[MAXP];
    int teams, players;                       /* slots used       */
    int bucket[BUCKETS];                      /* hash table       */
    int root;                                 /* root of BST      */
    Match queue[MAXM]; int front, rear;       /* fixtures queue   */
    Match stack[MAXM]; int top;               /* results stack    */
    int tree[64], koSize;                     /* knockout tree    */
} db;

/* ---------- input ---------- */
void readText(const char *msg, char *out) {
    char line[100];
    do {
        printf("%s", msg);
        if (!fgets(line, sizeof line, stdin)) exit(0);
        line[strcspn(line, "\r\n")] = '\0';
    } while (line[0] == '\0');
    line[LEN - 1] = '\0';              /* cut very long input */
    strcpy(out, line);
}

int readInt(const char *msg, int min, int max) {
    char text[LEN];
    int n;
    while (1) {
        readText(msg, text);
        if (sscanf(text, "%d", &n) == 1 && n >= min && n <= max) return n;
        printf("Enter a number from %d to %d\n", min, max);
    }
}

/* compare two names, ignoring capital letters */
int compare(const char *a, const char *b) {
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* ---------- hash table and BST ---------- */
int hash(const char *s) {
    unsigned h = 0;
    while (*s) h = h * 31 + tolower((unsigned char)*s++);
    return h % BUCKETS;
}

int findTeam(const char *name) {
    int t = db.bucket[hash(name)];
    while (t && compare(db.team[t].name, name) != 0) t = db.team[t].hashNext;
    return t;
}

void bstInsert(int *node, int t) {
    if (*node == 0) *node = t;
    else if (compare(db.team[t].name, db.team[*node].name) < 0)
        bstInsert(&db.team[*node].left, t);
    else
        bstInsert(&db.team[*node].right, t);
}

void inorder(int t) {                 /* left, node, right = A to Z */
    if (!t) return;
    inorder(db.team[t].left);
    printf("  %s\n", db.team[t].name);
    inorder(db.team[t].right);
}

/* search: go left or right until the name is found */
int bstSearch(int t, const char *name) {
    if (!t || compare(name, db.team[t].name) == 0) return t;
    if (compare(name, db.team[t].name) < 0) return bstSearch(db.team[t].left, name);
    return bstSearch(db.team[t].right, name);
}

void bstDelete(int *node, int t) {
    if (!*node) return;
    if (*node != t) {                                   /* keep looking */
        if (compare(db.team[t].name, db.team[*node].name) < 0)
            bstDelete(&db.team[*node].left, t);
        else
            bstDelete(&db.team[*node].right, t);
    }
    else if (!db.team[t].left)  *node = db.team[t].right;   /* 0 or 1 child */
    else if (!db.team[t].right) *node = db.team[t].left;
    else {                                              /* 2 children */
        int *link = &db.team[t].right, next;
        while (db.team[*link].left) link = &db.team[*link].left;
        next = *link;                                   /* inorder successor */
        *link = db.team[next].right;                    /* take it out       */
        db.team[next].left = db.team[t].left;           /* put it in place   */
        db.team[next].right = db.team[t].right;
        *node = next;
    }
}

/* put a team into the hash table and the BST */
void insertTeam(int t) {
    int h = hash(db.team[t].name);
    db.team[t].hashNext = db.bucket[h];                 /* head of chain */
    db.bucket[h] = t;
    db.team[t].left = db.team[t].right = 0;
    bstInsert(&db.root, t);
}

/* take a team out of both (call this before changing its name) */
void deleteTeam(int t) {
    int *link = &db.bucket[hash(db.team[t].name)];
    while (*link != t) link = &db.team[*link].hashNext;
    *link = db.team[t].hashNext;
    bstDelete(&db.root, t);
}

/* ---------- linked list of players ---------- */
void listInsert(int t, int p) {                         /* add at the end */
    int *link = &db.team[t].squad;
    while (*link) link = &db.player[*link].next;
    *link = p;
    db.player[p].next = 0;
}

void listDelete(int t, int p) {
    int *link = &db.team[t].squad;
    while (*link != p) link = &db.player[*link].next;    /* find the link to p */
    *link = db.player[p].next;                          /* skip over p        */
}

/* ---------- teams and players ---------- */
int askTeam(void) {
    char name[LEN];
    int t;
    readText("Team name: ", name);
    t = findTeam(name);
    if (!t) printf("Team not found\n");
    return t;
}

int askPlayer(void) {
    int p = readInt("Player ID: ", 1, MAXP - 1);
    if (p > db.players || !db.player[p].team) { printf("Player not found\n"); return 0; }
    return p;
}

int addTeam(const char *name) {
    if (db.rear) { printf("Fixtures already made\n"); return 0; }
    if (findTeam(name) || db.teams == MAXT - 1) { printf("Duplicate name or list full\n"); return 0; }
    snprintf(db.team[++db.teams].name, LEN, "%s", name);
    insertTeam(db.teams);
    return db.teams;
}

void addPlayer(int t, const char *name, int jersey) {
    int p;
    for (p = db.team[t].squad; p; p = db.player[p].next)
        if (db.player[p].jersey == jersey) { printf("Jersey already taken\n"); return; }
    if (db.players == MAXP - 1) { printf("Player list full\n"); return; }
    p = ++db.players;
    snprintf(db.player[p].name, LEN, "%s", name);
    db.player[p].team = t;
    db.player[p].jersey = jersey;
    listInsert(t, p);
}

void showSquad(int t) {
    int p;
    printf("\n%s\n", db.team[t].name);
    for (p = db.team[t].squad; p; p = db.player[p].next)     /* walk the linked list */
        printf("  ID %-3d #%-2d %-20s goals: %d\n", p, db.player[p].jersey,
               db.player[p].name, db.player[p].goals);
}

/* ---------- fixtures (queue) ---------- */
void makeFixtures(void) {
    int i, j;
    if (db.rear) { printf("Fixtures already made\n"); return; }
    for (i = 1; i <= db.teams; i++)
        for (j = i + 1; j <= db.teams; j++) {    /* every pair plays once */
            if (!db.team[i].name[0] || !db.team[j].name[0]) continue;
            db.queue[db.rear].home = i;          /* enqueue */
            db.queue[db.rear].away = j;
            db.rear++;
        }
    printf("%d matches created\n", db.rear);
}

void showFixtures(void) {
    int i;
    if (db.front == db.rear) printf("No league matches waiting\n");
    for (i = db.front; i < db.rear; i++)
        printf("%3d. %s vs %s\n", i + 1, db.team[db.queue[i].home].name,
               db.team[db.queue[i].away].name);
}

/* ---------- results (stack) ---------- */

/* sign is +1 to add a result and -1 to undo it */
void apply(const Match *m, int sign) {
    Team *h = &db.team[m->home], *a = &db.team[m->away];
    int i;
    for (i = 0; i < m->homeGoals; i++) db.player[m->scorer[0][i]].goals += sign;
    for (i = 0; i < m->awayGoals; i++) db.player[m->scorer[1][i]].goals += sign;
    if (m->node) return;                 /* knockout does not change the table */

    h->gf += sign * m->homeGoals;  h->ga += sign * m->awayGoals;
    a->gf += sign * m->awayGoals;  a->ga += sign * m->homeGoals;
    if (m->homeGoals > m->awayGoals)      { h->won += sign; a->lost += sign; h->points += 3 * sign; }
    else if (m->homeGoals < m->awayGoals) { a->won += sign; h->lost += sign; a->points += 3 * sign; }
    else { h->drawn += sign; a->drawn += sign; h->points += sign; a->points += sign; }
}

void askScorers(int team, int ids[], int goals) {
    int i;
    if (goals) showSquad(team);
    for (i = 0; i < goals; i++) {
        while (1) {
            ids[i] = readInt("Scorer ID (0 = unknown): ", 0, MAXP - 1);
            if (ids[i] == 0 || db.player[ids[i]].team == team) break;
            printf("Not a player of this team\n");
        }
    }
}

void enterResult(void) {
    Match m = {0};
    int level, i;
    if (db.front < db.rear) m = db.queue[db.front];      /* front of queue */
    else                                                 /* next knockout match */
        for (level = db.koSize / 2; level >= 1 && !m.node; level /= 2)
            for (i = level; i < 2 * level; i++)
                if (!db.tree[i]) {
                    m.node = i;
                    m.home = db.tree[2 * i];             /* left child  */
                    m.away = db.tree[2 * i + 1];         /* right child */
                    break;
                }
    if (!m.home) { printf("No match to play\n"); return; }

    printf("\n%s vs %s\n", db.team[m.home].name, db.team[m.away].name);
    m.homeGoals = readInt("Home goals: ", 0, MAXG);
    m.awayGoals = readInt("Away goals: ", 0, MAXG);
    askScorers(m.home, m.scorer[0], m.homeGoals);
    askScorers(m.away, m.scorer[1], m.awayGoals);

    if (m.node) {
        int side = m.homeGoals > m.awayGoals ? 1 : 2;
        if (m.homeGoals == m.awayGoals)
            side = readInt("Draw. Penalty winner (1 = home, 2 = away): ", 1, 2);
        m.winner = side == 1 ? m.home : m.away;
        db.tree[m.node] = m.winner;
    } else {
        db.front++;                                      /* dequeue */
    }
    apply(&m, +1);
    db.stack[db.top++] = m;                              /* push */
    printf("Result saved\n");
}

void undo(void) {
    Match *m;
    if (!db.top) { printf("Nothing to undo\n"); return; }
    m = &db.stack[--db.top];                             /* pop */
    apply(m, -1);
    if (m->node) db.tree[m->node] = 0;
    else { db.front--; db.koSize = 0; }    /* match goes back; bracket is reset */
    printf("Undone: %s %d - %d %s\n", db.team[m->home].name, m->homeGoals,
           m->awayGoals, db.team[m->away].name);
}

void history(void) {
    int i;
    for (i = 0; i < db.top; i++) {
        Match *m = &db.stack[i];
        printf("%3d. %s %d - %d %s", i + 1, db.team[m->home].name, m->homeGoals,
               m->awayGoals, db.team[m->away].name);
        if (m->node) printf("  [knockout, winner: %s]", db.team[m->winner].name);
        printf("\n");
    }
}

/* ---------- max-heap ---------- */
typedef struct { long long key; int id; } Item;
Item heap[MAXP];
int heapSize;

void swap(int i, int j) { Item t = heap[i]; heap[i] = heap[j]; heap[j] = t; }

void push(long long key, int id) {
    int i = heapSize++;
    heap[i].key = key;
    heap[i].id = id;
    while (i > 0 && heap[i].key > heap[(i - 1) / 2].key) {   /* move up */
        swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

int pop(void) {
    int id = heap[0].id, i = 0, child;
    heap[0] = heap[--heapSize];
    while ((child = 2 * i + 1) < heapSize) {                 /* move down */
        if (child + 1 < heapSize && heap[child + 1].key > heap[child].key) child++;
        if (heap[i].key >= heap[child].key) break;
        swap(i, child);
        i = child;
    }
    return id;
}

/* order: points, then goal difference, then goals scored */
void fillTable(void) {
    int i;
    heapSize = 0;
    for (i = 1; i <= db.teams; i++) {
        Team *t = &db.team[i];
        if (t->name[0])
            push(t->points * 10000000000LL + (t->gf - t->ga + 1000) * 1000000LL
                 + t->gf * 1000 + (999 - i), i);
    }
}

void showTable(void) {
    int rank = 1;
    fillTable();
    printf("\n#  %-20s  P  W  D  L GF GA Pts\n", "Team");
    while (heapSize) {
        Team *t = &db.team[pop()];
        printf("%-2d %-20s %2d %2d %2d %2d %2d %2d %3d\n", rank++, t->name,
               t->won + t->drawn + t->lost, t->won, t->drawn, t->lost,
               t->gf, t->ga, t->points);
    }
}

void topScorers(void) {
    int i;
    heapSize = 0;
    for (i = 1; i <= db.players; i++)
        if (db.player[i].goals) push(db.player[i].goals, i);
    for (i = 1; i <= 10 && heapSize; i++) {
        Player *p = &db.player[pop()];
        printf("%2d. %-20s %-20s %d\n", i, p->name, db.team[p->team].name, p->goals);
    }
}

/* ---------- knockout (binary tree stored in an array) ----------
   tree[1] is the final. Children of tree[i] are tree[2i] and tree[2i+1]. */
void startKnockout(void) {
    int order[3][8] = { {0,1}, {0,3,1,2}, {0,7,3,4,1,6,2,5} };  /* best vs worst */
    int seed[MAXT], n = 0, size, row, i;
    if (!db.rear || db.front < db.rear || db.koSize) {
        printf("Finish the league first (knockout can start only once)\n");
        return;
    }
    fillTable();
    while (heapSize) seed[n++] = pop();
    size = n >= 8 ? 8 : n >= 4 ? 4 : 2;
    row = size == 8 ? 2 : size == 4 ? 1 : 0;
    memset(db.tree, 0, sizeof db.tree);
    for (i = 0; i < size; i++) db.tree[size + i] = seed[order[row][i]];  /* leaves */
    db.koSize = size;
    printf("Knockout started with top %d teams\n", size);
}

void showBracket(int i, int depth) {      /* sideways: final is on the left */
    if (i >= 2 * db.koSize) return;
    showBracket(2 * i + 1, depth + 1);
    printf("%*s[%s]\n", depth * 14, "", db.tree[i] ? db.team[db.tree[i]].name : "?");
    showBracket(2 * i, depth + 1);
}

/* ---------- search, file, demo ---------- */
int contains(const char *text, const char *part) {
    size_t i, n = strlen(part);
    for (; *text; text++) {
        for (i = 0; i < n && tolower((unsigned char)text[i]) == tolower((unsigned char)part[i]); i++);
        if (i == n) return 1;
    }
    return 0;
}

void search(void) {
    char part[LEN];
    int i;
    readText("Name or part of name: ", part);
    i = bstSearch(db.root, part);          /* exact team name: BST search */
    if (i) { showSquad(i); return; }
    for (i = 1; i <= db.teams; i++)        /* otherwise: linear search */
        if (db.team[i].name[0] && contains(db.team[i].name, part))
            printf("Team: %s\n", db.team[i].name);
    for (i = 1; i <= db.players; i++)
        if (db.player[i].team && contains(db.player[i].name, part))
            printf("Player: ID %d %s (%s)\n", i, db.player[i].name,
                   db.team[db.player[i].team].name);
}

void save(void) {
    FILE *f = fopen("tournament.bin", "wb");
    if (f && fwrite(&db, sizeof db, 1, f) == 1) printf("Saved\n");
    else printf("Save failed\n");
    if (f) fclose(f);
}

void load(void) {
    static char buffer[sizeof db];
    FILE *f = fopen("tournament.bin", "rb");
    if (f && fread(buffer, sizeof db, 1, f) == 1) {
        memcpy(&db, buffer, sizeof db);
        printf("Loaded\n");
    } else printf("No saved file\n");
    if (f) fclose(f);
}

void demo(void) {
    const char *teams[] = {"Falcons","Tigers","Lions","Eagles","Sharks","Wolves","Panthers","Hawks"};
    const char *players[] = {"Ali","Bilal","Hamza","Usman","Zain","Saad","Umar","Fahad"};
    const char *last[] = {"Khan","Raza","Malik"};
    int i, j;
    memset(&db, 0, sizeof db);
    for (i = 0; i < 8; i++) {
        int t = addTeam(teams[i]);
        for (j = 0; j < 3; j++) {
            char name[LEN];
            snprintf(name, LEN, "%s %s", players[i], last[j]);
            addPlayer(t, name, j + 7);
        }
    }
    makeFixtures();

    /* play the first 25 matches, leaving 3 to enter in the viva */
    int score[25][2] = {
        {2,1},{3,0},{1,1},{2,0},{4,1},{2,2},{3,1},
        {1,0},{2,1},{0,0},{3,2},{1,2},{2,0},
        {0,1},{2,2},{3,1},{1,0},{2,3},
        {1,1},{2,0},{0,2},{1,3},
        {2,1},{0,0},{1,2}
    };
    for (i = 0; i < 25; i++) {
        Match m = db.queue[db.front++];                 /* dequeue */
        m.homeGoals = score[i][0];
        m.awayGoals = score[i][1];
        /* each team has 3 players, so team t has IDs 3t-2 to 3t.
           The first player scores more often than the others. */
        for (j = 0; j < m.homeGoals; j++) m.scorer[0][j] = 3 * m.home - 2 + j % 3;
        for (j = 0; j < m.awayGoals; j++) m.scorer[1][j] = 3 * m.away - 2 + (i + j) % 3;
        apply(&m, +1);
        db.stack[db.top++] = m;                         /* push */
    }
    printf("Ready data loaded: 8 teams, 24 players, 25 results, 3 matches left\n");
}

/* ---------- menu ---------- */
int main(void) {
    char name[LEN];
    int c, t, p;
    demo();                      /* start with ready data */
    while (1) {
        printf("\n===== FOOTBALL TOURNAMENT MANAGER =====\n"
               " 1 Add team          11 Enter result\n"
               " 2 Rename team       12 Points table\n"
               " 3 Remove team       13 Top scorers\n"
               " 4 List teams (A-Z)  14 Start knockout\n"
               " 5 Add player        15 Show bracket\n"
               " 6 Rename player     16 Match history\n"
               " 7 Remove player     17 Undo\n"
               " 8 View squad        18 Save\n"
               " 9 Make fixtures     19 Load\n"
               "10 Show fixtures     20 Demo data\n"
               "21 Search            22 Clear all data\n"
               " 0 Exit\n");
        c = readInt("Choice: ", 0, 22);
        switch (c) {
        case 0: return 0;
        case 1: readText("Team name: ", name); addTeam(name); break;
        case 2:
            if (!(t = askTeam())) break;
            readText("New name: ", name);
            if (findTeam(name) && findTeam(name) != t) { printf("Name already used\n"); break; }
            deleteTeam(t);
            strcpy(db.team[t].name, name);
            insertTeam(t); break;
        case 3:
            if (db.rear) printf("Fixtures already made\n");
            else if ((t = askTeam())) {
                for (p = db.team[t].squad; p; p = db.player[p].next) db.player[p].team = 0;
                deleteTeam(t);
                db.team[t].name[0] = '\0';
            }
            break;
        case 4: inorder(db.root); break;
        case 5:
            if (!(t = askTeam())) break;
            readText("Player name: ", name);
            addPlayer(t, name, readInt("Jersey (1-99): ", 1, 99)); break;
        case 6: if ((p = askPlayer())) readText("New name: ", db.player[p].name); break;
        case 7:
            if (!(p = askPlayer())) break;
            if (db.player[p].goals) printf("Cannot remove a player who has scored\n");
            else { listDelete(db.player[p].team, p); db.player[p].team = 0; }
            break;
        case 8: if ((t = askTeam())) showSquad(t); break;
        case 9: makeFixtures(); break;
        case 10: showFixtures(); break;
        case 11: enterResult(); break;
        case 12: showTable(); break;
        case 13: topScorers(); break;
        case 14: startKnockout(); break;
        case 15:
            if (!db.koSize) { printf("Knockout not started\n"); break; }
            showBracket(1, 0);
            if (db.tree[1]) printf("CHAMPIONS: %s\n", db.team[db.tree[1]].name);
            break;
        case 16: history(); break;
        case 17: undo(); break;
        case 18: save(); break;
        case 19: load(); break;
        case 20: demo(); break;
        case 21: search(); break;
        case 22: memset(&db, 0, sizeof db); printf("All data cleared\n"); break;
        }
    }
}

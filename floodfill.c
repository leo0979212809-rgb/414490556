#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define N 15

typedef struct {
    int r;
    int c;
} point;

typedef struct node {
    point item;
    struct node* next;
} node;

typedef struct {
    node* first;
    node* last;
    int size;
} queue;

void iniqueue(queue* q) {
    q->first = NULL;
    q->last = NULL;
    q->size = 0;
}

bool isempty(queue* q) {
    return q->first == NULL;
}

void inqueue(queue* q, point p) {
    node* newnode = (node*)malloc(sizeof(node));
    newnode->item = p;
    newnode->next = NULL;
    if (q->last == NULL) {
        q->first = newnode;
        q->last = newnode;
    } else {
        q->last->next = newnode;
        q->last = newnode;
    }
    q->size++;
}

point outqueue(queue* q) {
    node* delnode = q->first;
    point p = delnode->item;
    q->first = q->first->next;
    if (q->first == NULL) {
        q->last = NULL;
    }
    free(delnode);
    q->size--;
    return p;
}

void delqueue(queue* q) {
    while (!isempty(q)) {
        outqueue(q);
    }
}

int maze[N][N] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1},
    {1, 0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 0, 1, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1},
    {1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1},
    {1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0, 1},
    {1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}
};

int dist[N][N];
point order[N * N];
int order_qsize[N * N];
int order_len = 0;
int discovered = 0;
int dequeued = 0;
int expanded = 0;

int dr[4] = {1, -1, 0, 0};
int dc[4] = {0, 0, 1, -1};

static bool inRange(int r, int c) {
    return r >= 0 && r < N && c >= 0 && c < N;
}

static void floodFillBFS(point start) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            dist[i][j] = -1;
        }
    }
    order_len = 0;
    discovered = 0;
    dequeued = 0;
    expanded = 0;
    if (!inRange(start.r, start.c) || maze[start.r][start.c] == 1) {
        return;
    }
    queue q;
    iniqueue(&q);
    inqueue(&q, start);
    dist[start.r][start.c] = 0;
    discovered++;
    while (!isempty(&q)) {
        point cur = outqueue(&q);
        dequeued++;
        order[order_len] = cur;
        order_qsize[order_len] = q.size;
        order_len++;
        expanded++;
        for (int d = 0; d < 4; d++) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (!inRange(nr, nc)) continue;
            if (maze[nr][nc] == 1) continue;
            if (dist[nr][nc] != -1) continue;
            dist[nr][nc] = dist[cur.r][cur.c] + 1;
            inqueue(&q, (point){nr, nc});
            discovered++;
        }
    }
    delqueue(&q);
}

static int tracePath(point start, point end, point path[]) {
    if (dist[end.r][end.c] == -1) {
        return 0;
    }
    point rev[N * N];
    int k = 0;
    point cur = end;
    rev[k++] = cur;
    while (!(cur.r == start.r && cur.c == start.c)) {
        int next_d = dist[cur.r][cur.c] - 1;
        bool moved = false;
        for (int d = 0; d < 4; d++) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (inRange(nr, nc) && dist[nr][nc] == next_d) {
                cur = (point){nr, nc};
                rev[k++] = cur;
                moved = true;
                break;
            }
        }
        if (!moved) {
            return 0;
        }
    }
    for (int i = 0; i < k; i++) {
        path[i] = rev[k - 1 - i];
    }
    return k;
}

static void print_json(point start, point end, point path[], int path_len, bool found) {
    printf("{\n");
    printf("  \"name\": \"Flood Fill (Full Region)\",\n");
    printf("  \"file\": \"floodfill.c\",\n");
    printf("  \"rows\": %d,\n", N);
    printf("  \"cols\": %d,\n", N);
    printf("  \"hasBorder\": true,\n");
    printf("  \"start\": [%d, %d],\n", start.r, start.c);
    printf("  \"end\": [%d, %d],\n", end.r, end.c);
    printf("  \"found\": %s,\n", found ? "true" : "false");
    printf("  \"steps\": %d,\n", found ? dist[end.r][end.c] : -1);
    printf("  \"discovered\": %d,\n", discovered);
    printf("  \"dequeued\": %d,\n", dequeued);
    printf("  \"expanded\": %d,\n", expanded);
    printf("  \"dirs\": [[1,0],[-1,0],[0,1],[0,-1]],\n");
    printf("  \"maze\": [\n");
    for (int i = 0; i < N; i++) {
        printf("    [");
        for (int j = 0; j < N; j++) {
            printf("%d%s", maze[i][j], j + 1 < N ? ", " : "");
        }
        printf("]%s\n", i + 1 < N ? "," : "");
    }
    printf("  ],\n");
    printf("  \"dist\": [\n");
    for (int i = 0; i < N; i++) {
        printf("    [");
        for (int j = 0; j < N; j++) {
            printf("%d%s", dist[i][j], j + 1 < N ? ", " : "");
        }
        printf("]%s\n", i + 1 < N ? "," : "");
    }
    printf("  ],\n");
    printf("  \"path\": [");
    for (int i = 0; i < path_len; i++) {
        printf("[%d, %d]%s", path[i].r, path[i].c, i + 1 < path_len ? ", " : "");
    }
    printf("],\n");
    printf("  \"order\": [");
    for (int i = 0; i < order_len; i++) {
        printf("[%d, %d, %d, %d]%s",
               order[i].r, order[i].c, dist[order[i].r][order[i].c], order_qsize[i],
               i + 1 < order_len ? ", " : "");
    }
    printf("]\n");
    printf("}\n");
}

static void print_text(point start, point end, point path[], int path_len, bool found) {
    bool on_path[N][N];
    memset(on_path, 0, sizeof(on_path));
    for (int i = 0; i < path_len; i++) {
        on_path[path[i].r][path[i].c] = true;
    }
    printf("Flood Fill BFS Result (%dx%d)\n", N, N);
    printf("Start: (%d, %d)  End: (%d, %d)\n", start.r, start.c, end.r, end.c);
    printf("Found: %s  Shortest Distance: %d\n", found ? "Yes" : "No", found ? dist[end.r][end.c] : -1);
    printf("Discovered: %d  Dequeued: %d  Expanded: %d\n\n", discovered, dequeued, expanded);
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (maze[i][j] == 1) {
                printf("## ");
            } else if (dist[i][j] == -1) {
                printf(".. ");
            } else {
                printf("%2d ", dist[i][j]);
            }
        }
        printf("\n");
    }
    if (found) {
        printf("\nBacktracked Path (%d nodes): ", path_len);
        for (int i = 0; i < path_len; i++) {
            printf("(%d,%d)%s", path[i].r, path[i].c, i + 1 < path_len ? " -> " : "\n");
        }
    } else {
        printf("\nCannot reach E\n");
    }
}

int main(int argc, char* argv[]) {
    bool json_mode = (argc > 1 && strcmp(argv[1], "--json") == 0);
    point start = {1, 1};
    point end = {N - 2, N - 2};
    floodFillBFS(start);
    point path[N * N];
    int path_len = tracePath(start, end, path);
    bool found = path_len > 0;
    if (json_mode) {
        print_json(start, end, path, path_len, found);
    } else {
        print_text(start, end, path, path_len, found);
    }
    return 0;
}

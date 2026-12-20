#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define R 13
#define C 13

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

static void print_json(
    int maze[R][C],
    int dist[R][C],
    point start,
    point end,
    point path[],
    int path_len,
    point order[],
    int order_qsize[],
    int order_len,
    int discovered,
    int dequeued,
    int expanded,
    bool found
) {
    printf("{\n");
    printf("  \"name\": \"BFS (Early Stop)\",\n");
    printf("  \"file\": \"bfs.c\",\n");
    printf("  \"rows\": %d,\n", R);
    printf("  \"cols\": %d,\n", C);
    printf("  \"hasBorder\": false,\n");
    printf("  \"start\": [%d, %d],\n", start.r, start.c);
    printf("  \"end\": [%d, %d],\n", end.r, end.c);
    printf("  \"found\": %s,\n", found ? "true" : "false");
    printf("  \"steps\": %d,\n", found ? dist[end.r][end.c] : -1);
    printf("  \"discovered\": %d,\n", discovered);
    printf("  \"dequeued\": %d,\n", dequeued);
    printf("  \"expanded\": %d,\n", expanded);
    printf("  \"dirs\": [[-1,0],[1,0],[0,-1],[0,1]],\n");
    printf("  \"maze\": [\n");
    for (int i = 0; i < R; i++) {
        printf("    [");
        for (int j = 0; j < C; j++) {
            printf("%d%s", maze[i][j], j + 1 < C ? ", " : "");
        }
        printf("]%s\n", i + 1 < R ? "," : "");
    }
    printf("  ],\n");
    printf("  \"dist\": [\n");
    for (int i = 0; i < R; i++) {
        printf("    [");
        for (int j = 0; j < C; j++) {
            printf("%d%s", dist[i][j], j + 1 < C ? ", " : "");
        }
        printf("]%s\n", i + 1 < R ? "," : "");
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

static void print_text(
    int maze[R][C],
    int dist[R][C],
    point start,
    point end,
    point path[],
    int path_len,
    int discovered,
    int dequeued,
    int expanded,
    bool found
) {
    bool on_path[R][C];
    memset(on_path, 0, sizeof(on_path));
    for (int i = 0; i < path_len; i++) {
        on_path[path[i].r][path[i].c] = true;
    }
    printf("BFS Result (%dx%d)\n", R, C);
    printf("Start: (%d, %d)  End: (%d, %d)\n", start.r, start.c, end.r, end.c);
    printf("Found: %s  Minimum Steps: %d\n", found ? "Yes" : "No", found ? dist[end.r][end.c] : -1);
    printf("Discovered: %d  Dequeued: %d  Expanded: %d\n\n", discovered, dequeued, expanded);
    for (int i = 0; i < R; i++) {
        for (int j = 0; j < C; j++) {
            if (maze[i][j] == 1) {
                printf("## ");
            } else if (i == start.r && j == start.c) {
                printf(" S ");
            } else if (i == end.r && j == end.c) {
                printf(" E ");
            } else if (on_path[i][j]) {
                printf(" * ");
            } else if (dist[i][j] == -1) {
                printf(".. ");
            } else {
                printf("%2d ", dist[i][j]);
            }
        }
        printf("\n");
    }
    printf("\nPath (%d nodes): ", path_len);
    for (int i = 0; i < path_len; i++) {
        printf("(%d,%d)%s", path[i].r, path[i].c, i + 1 < path_len ? " -> " : "\n");
    }
}

int main(int argc, char* argv[]) {
    bool json_mode = (argc > 1 && strcmp(argv[1], "--json") == 0);
    int maze[R][C] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0},
        {0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 0, 1, 0},
        {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0},
        {0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0},
        {0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1},
        {0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1},
        {0, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0},
        {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
        {0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 0, 0},
        {0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
    };
    point start = {0, 0};
    point end = {12, 12};
    int dist[R][C];
    point parent[R][C];
    for (int i = 0; i < R; i++) {
        for (int j = 0; j < C; j++) {
            dist[i][j] = -1;
            parent[i][j] = (point){-1, -1};
        }
    }
    point order[R * C];
    int order_qsize[R * C];
    int order_len = 0;
    int discovered = 0;
    int dequeued = 0;
    int expanded = 0;
    bool found = false;
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    queue q;
    iniqueue(&q);
    if (maze[start.r][start.c] == 0) {
        inqueue(&q, start);
        dist[start.r][start.c] = 0;
        discovered++;
    }
    while (!isempty(&q)) {
        point cur = outqueue(&q);
        dequeued++;
        order[order_len] = cur;
        order_qsize[order_len] = q.size;
        order_len++;
        if (cur.r == end.r && cur.c == end.c) {
            found = true;
            break;
        }
        expanded++;
        for (int d = 0; d < 4; d++) {
            int nr = cur.r + dr[d];
            int nc = cur.c + dc[d];
            if (nr >= 0 && nr < R && nc >= 0 && nc < C && maze[nr][nc] == 0 && dist[nr][nc] == -1) {
                dist[nr][nc] = dist[cur.r][cur.c] + 1;
                parent[nr][nc] = cur;
                inqueue(&q, (point){nr, nc});
                discovered++;
            }
        }
    }
    delqueue(&q);
    point rev[R * C];
    point path[R * C];
    int path_len = 0;
    if (found) {
        point cur = end;
        int k = 0;
        while (cur.r != -1 && cur.c != -1) {
            rev[k++] = cur;
            cur = parent[cur.r][cur.c];
        }
        for (int i = 0; i < k; i++) {
            path[i] = rev[k - 1 - i];
        }
        path_len = k;
    }
    if (json_mode) {
        print_json(maze, dist, start, end, path, path_len, order, order_qsize, order_len, discovered, dequeued, expanded, found);
    } else {
        print_text(maze, dist, start, end, path, path_len, discovered, dequeued, expanded, found);
    }
    return 0;
}

#include "graph.h"
#include "../test.h"

/* 第 09 题。记录真实出队顺序，允许邻居顺序不同。 */
static int order[JUNCTIONS], used;
void visit_junction(int u) {
    if (used < JUNCTIONS) order[used] = u;
    ++used;
}
static void link_rooms(Cave *g, int a, int b) {
    g->adj[a][g->degree[a]++] = b;
    g->adj[b][g->degree[b]++] = a;
}

static int verify_route(const Cave *g, int start, int end, int expected) {
    int buf[JUNCTIONS + 2] = {-123};
    buf[JUNCTIONS + 1] = -321;
    used = 0;
    int size = shortest_path(g,start,end,buf+1);
    if (size != expected) {
        printf("  期望从 %d 到 %d 返回 %d 个路口，实际 %d。\n",start,end,expected,size);
        return 0;
    }
    EXPECT(buf[0] == -123 && buf[JUNCTIONS+1] == -321);
    if (used < 1 || used > g->n || order[0] != start) {
        puts("  期望每次出队后调用 visit_junction(u)，从起点开始且不重复。");
        return 0;
    }
    /* 同一结点发现的新邻居必须连在一起入队，组内次序自由。 */
    int seen[JUNCTIONS] = {0}, parent[JUNCTIONS], depth[JUNCTIONS] = {0};
    int tail = 1, reached = 0;
    seen[start] = 1;
    for (int i = 0; i < used; ++i) {
        int u = order[i];
        EXPECT(i < tail && u >= 0 && u < g->n);
        if (u == end) reached = 1;
        if (u == end && i == used-1) break;
        int pending[JUNCTIONS] = {0}, count = 0;
        for (int j = 0; j < g->degree[u]; ++j) {
            int v = g->adj[u][j];
            if (seen[v]) continue;
            seen[v] = pending[v] = 1;
            parent[v] = u;
            depth[v] = depth[u] + 1;
            ++count;
        }
        for (int j = 0; j < count && tail+j < used; ++j) {
            int v = order[tail+j];
            if (v < 0 || v >= g->n || !pending[v]) {
                puts("  期望按队列顺序逐层访问。请在入队时标记，出队时记录。");
                return 0;
            }
            pending[v] = 0;
        }
        tail += count;
    }
    EXPECT(reached == (size > 0));
    EXPECT(order[used-1] == end || used == tail);
    if (size) {
        EXPECT(depth[end] + 1 == size && buf[1] == start && buf[size] == end);
        for (int i = size, u = end; i > 1; --i) {
            u = parent[u];
            if (buf[i-1] != u) {
                puts("  期望沿首次发现的前驱还原路径，再按起点到终点的顺序写入 path。");
                return 0;
            }
        }
    }
    return 1;
}

static int test_shortest_path(void) {
    puts("\n  1/5 起点就是终点");
    Cave single = {.n=1};
    EXPECT(verify_route(&single,0,0,1));
    puts("  2/5 走不通的岔路与孤立出口");
    Cave fork = {.n=6};
    link_rooms(&fork,0,1); link_rooms(&fork,0,2); link_rooms(&fork,2,3); link_rooms(&fork,2,4);
    EXPECT(verify_route(&fork,1,5,0));
    EXPECT(verify_route(&fork,3,1,4));
    puts("  3/5 有环和等长分支，检查出队顺序与前驱");
    link_rooms(&fork,1,3); link_rooms(&fork,4,5); link_rooms(&fork,3,5);
    EXPECT(verify_route(&fork,0,5,4));
    EXPECT(verify_route(&fork,5,0,4));
    puts("  4/5 月河洞窟，两个方向和不同出发点");
    Cave moon = {.n=47};
    const Edge lanes[] = {
        {1,0},{11,8},{1,30},{21,1},{10,11},{11,20},{25,33},{33,42},{3,4},
        {2,12},{28,36},{10,19},{20,29},{31,32},{4,14},{17,18},{14,15},{12,21},
        {9,10},{33,34},{13,22},{34,43},{32,41},{42,43},{27,35},{30,31},{44,45},
        {17,26},{36,45},{23,31},{22,23},{24,32},{38,39},{24,25},{32,33},{3,13},
        {19,20},{2,3},{9,18},{26,27},{35,36},{4,5},{15,16},{28,29},{16,17},
        {23,24},{7,17},{27,28},{5,6},{36,37},{40,41},{14,23},{41,42},{5,15},
        {45,46},{37,46},{34,35},{31,40},{30,39},{12,13},{13,14}
    };
    for (unsigned i = 0; i < sizeof lanes / sizeof lanes[0]; ++i)
        link_rooms(&moon,lanes[i].u,lanes[i].v);
    EXPECT(verify_route(&moon,1,8,13));
    EXPECT(verify_route(&moon,8,1,13));
    EXPECT(verify_route(&moon,4,8,10));
    printf("  5/5 %d 个路口，长通道和宽队列\n", JUNCTIONS);
    Cave chain = {.n=JUNCTIONS}, star = {.n=JUNCTIONS};
    for (int i = 1; i < JUNCTIONS; ++i) {
        link_rooms(&chain,i-1,i);
        link_rooms(&star,0,i);
    }
    EXPECT(verify_route(&chain,JUNCTIONS-1,0,JUNCTIONS));
    EXPECT(verify_route(&star,0,JUNCTIONS-1,2));
    return 1;
}

static const Test cases[] = {
    {9, "shortest_path", "grotto", test_shortest_path},
};

const Suite graph_suite = {"graph", cases, sizeof cases / sizeof cases[0]};

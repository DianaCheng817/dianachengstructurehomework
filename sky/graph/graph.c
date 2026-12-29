#include "graph.h"
#include <stddef.h>

/* 图。在此实现接口，可添加 static 辅助函数。-2 表示尚未完成。 */

/* 09 赶往祭场。每次出队时用 visit_junction(u) 记录路口，供游戏回放。
   无权图用 BFS 逐层扩展：入队即标已访问，出队时记录并检查是否到达。
   路径沿"首次发现的前驱"回溯，再反转成起点到终点。 */
int shortest_path(const Cave *g, int start, int end, int path[JUNCTIONS]) {
    if (g == NULL || g->n <= 0 || start < 0 || start >= g->n || end < 0 || end >= g->n)
        return 0;

    int seen[JUNCTIONS] = {0};
    int prev[JUNCTIONS];
    int queue[JUNCTIONS];
    int head = 0, tail = 0;

    for (int i = 0; i < JUNCTIONS; ++i) prev[i] = -1;

    if (start == end) {                       /* 原地：也要记录这个路口 */
        visit_junction(start);
        if (path != NULL) path[0] = start;
        return 1;
    }

    seen[start] = 1;
    queue[tail++] = start;

    int found = 0;
    while (head < tail) {
        int u = queue[head++];
        visit_junction(u);                    /* 每次出队立刻记录 */
        if (u == end) { found = 1; break; }   /* 终点出队即可停止 */

        for (int i = 0; i < g->degree[u]; ++i) {
            int v = g->adj[u][i];
            if (v < 0 || v >= g->n || seen[v]) continue;
            seen[v] = 1;                      /* 入队时标记，避免重复入队 */
            prev[v] = u;
            queue[tail++] = v;
        }
    }

    if (!found) return 0;                     /* 走不通：已搜完所有可达路口 */

    /* 从终点沿前驱退回起点，暂存后反转 */
    int tmp[JUNCTIONS];
    int count = 0;
    for (int u = end; count < JUNCTIONS; u = prev[u]) {
        tmp[count++] = u;
        if (u == start) break;
        if (prev[u] == -1) return 0;           /* 前驱链异常，防御 */
    }
    if (path != NULL)
        for (int i = 0; i < count; ++i) path[i] = tmp[count - 1 - i];
    return count;
}

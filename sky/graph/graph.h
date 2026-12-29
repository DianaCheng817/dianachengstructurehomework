#ifndef TRILOGY_GRAPH_H
#define TRILOGY_GRAPH_H
#include <stdint.h>

/* 图。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */
enum { JUNCTIONS=64 };
typedef struct { int u,v; } Edge;
/* 无权无向简单图。顶点为 0..n-1，adj[u] 的前 degree[u] 项是 u 的邻居。 */
typedef struct { int n, degree[JUNCTIONS], adj[JUNCTIONS][JUNCTIONS]; } Cave;

/* 09 赶往祭场。用 BFS 在无权图中找通道数最少的一条路。
   1 <= g->n <= JUNCTIONS，起点和终点合法。每个路口只入队一次，每次出队立刻调用 visit_junction(u)
   记录该路口，包括起点和终点。终点出队后可以停止，走不通时搜完所有可达路口。
   path 按起点到终点的顺序写入，返回顶点数。原地返回 1，无路返回 0。
   同层邻居顺序自选，沿首次发现各路口的前驱回溯。时间 O(V+E)，额外空间 O(V)。 */
void visit_junction(int u);
int shortest_path(const Cave *g, int start, int end, int path[JUNCTIONS]);

#endif

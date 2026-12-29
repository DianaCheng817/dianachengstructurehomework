#ifndef CLASSROOM_SAVE_PROBE
#define CLASSROOM_SAVE_PROBE
/* 仅在第 10 题最后一组测试中启用计数与分配失败模拟。 */
#include <stdlib.h>
typedef struct {
    int active, remaining, live;
} SaveProbe;
extern SaveProbe classroom_save_probe;
static inline int save_probe_fail(void) {
    if (!classroom_save_probe.active || classroom_save_probe.remaining<0) return 0;
    if (!classroom_save_probe.remaining) return 1;
    --classroom_save_probe.remaining;
    return 0;
}
static inline void *save_probe_malloc(size_t n) {
    if (save_probe_fail()) return NULL;
    void *p=malloc(n);
    if (p && classroom_save_probe.active) ++classroom_save_probe.live;
    return p;
}
static inline void *save_probe_calloc(size_t n, size_t size) {
    if (save_probe_fail()) return NULL;
    void *p=calloc(n,size);
    if (p && classroom_save_probe.active) ++classroom_save_probe.live;
    return p;
}
static inline void save_probe_free(void *p) {
    if (p && classroom_save_probe.active) --classroom_save_probe.live;
    free(p);
}
#define malloc(n) save_probe_malloc(n)
#define calloc(n, size) save_probe_calloc(n, size)
#define free(p) save_probe_free(p)
#endif

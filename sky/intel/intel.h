#ifndef COURSE_INTEL_H
#define COURSE_INTEL_H
#include <stdlib.h>
#include <string.h>

/* 15 斥候密报。只需在 intel.c 补全三个函数。
   输入表已初始化。key 是 1 至 63 字节的 UTF-8 字符串，id 为正整数。
   不要求扩容、删除或联合检索。 */
enum { TABLE_SIZE = 7, KEY_CAP = 64 };

typedef struct IntelNode {
    int id;
    struct IntelNode *next;     /* 同一关键词的下一封密报 */
} IntelNode;

typedef struct Keyword {
    char key[KEY_CAP];
    IntelNode *reports;         /* 编号链的首结点 */
    struct Keyword *next;       /* 同一桶的下一个关键词 */
} Keyword;

typedef struct { Keyword *buckets[TABLE_SIZE]; } HashTable;

/* h 从 0 开始。按 unsigned char 逐字节执行 h = (31*h + byte) % TABLE_SIZE。
   不计算结尾的 '\0'。返回桶号。 */
unsigned hash(const char *key);

/* 新关键词插入桶头。已有关键词的编号按首次收到的顺序尾插。
   新增关联返回 1，相同关键词和编号已存在返回 0，分配失败返回 -1。
   后两种情况不改变表。不同关键词可以共用同一编号，各自有独立结点。 */
int insert(HashTable *table, const char *key, int id);

/* 按字符串内容匹配。只查对应桶，返回表内编号链的首地址，未找到返回 NULL。
   不复制、不改变表。调用者不释放返回值。 */
const IntelNode *search(const HashTable *table, const char *key);

/* 以下函数已提供。新建的结点都还没有接入表，分配失败时返回 NULL。 */
static inline Keyword *new_keyword(const char *key) {
    Keyword *k = malloc(sizeof *k);
    if (k) {
        strcpy(k->key, key);
        k->reports = NULL;
        k->next = NULL;
    }
    return k;
}

static inline IntelNode *new_report(int id) {
    IntelNode *r = malloc(sizeof *r);
    if (r) *r = (IntelNode){id, NULL};
    return r;
}

static inline void init_table(HashTable *table) {
    *table = (HashTable){0};
}

static inline void clear_table(HashTable *table) {
    for (int i = 0; i < TABLE_SIZE; ++i) {
        Keyword *k = table->buckets[i];
        while (k) {
            Keyword *next_key = k->next;
            IntelNode *r = k->reports;
            while (r) {
                IntelNode *next_report = r->next;
                free(r);
                r = next_report;
            }
            free(k);
            k = next_key;
        }
        table->buckets[i] = NULL;
    }
}
#endif

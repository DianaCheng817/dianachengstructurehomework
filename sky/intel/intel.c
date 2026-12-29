#include "intel.h"

/* 15 斥候密报
   桶内用 Keyword.next 连接不同的词，每个词用 reports 指向自己的编号链。
   试着依次插入 (神农鼎, 1)、(船舶, 6)、(神农鼎, 2)、(神农鼎, 1)。
   只写下面三个函数。结点创建、初始化和释放见 intel.h。 */

/* 中文按 UTF-8 无符号字节参与运算，所以必须强转成 unsigned char，
   否则高位为 1 的字节会按负值参与乘加，桶号就错了。 */
unsigned hash(const char *key) {
    unsigned h = 0;
    for (const unsigned char *p = (const unsigned char *)key; *p != 0; ++p)
        h = (31u * h + (unsigned)*p) % TABLE_SIZE;
    return h;
}

int insert(HashTable *table, const char *key, int id) {
    if (table == NULL || key == NULL) return -1;

    unsigned bucket = hash(key);

    /* 先找同桶里是否已有这个词 */
    for (Keyword *word = table->buckets[bucket]; word != NULL; word = word->next) {
        if (strcmp(word->key, key) != 0) continue;

        /* 同词：编号已存在就不重复插入 */
        for (const IntelNode *r = word->reports; r != NULL; r = r->next)
            if (r->id == id) return 0;

        IntelNode *node = new_report(id);
        if (node == NULL) return -1;                    /* 分配失败，表不变 */

        if (word->reports == NULL) {                    /* 理论上不会空，防御 */
            word->reports = node;
        } else {
            IntelNode *tail = word->reports;           /* 按收到顺序尾插 */
            while (tail->next != NULL) tail = tail->next;
            tail->next = node;
        }
        return 1;
    }

    /* 新词：先分配两个结点，都成功才挂到桶头 */
    Keyword *fresh = new_keyword(key);
    if (fresh == NULL) return -1;
    IntelNode *node = new_report(id);
    if (node == NULL) {
        free(fresh);
        return -1;
    }
    fresh->reports = node;
    fresh->next = table->buckets[bucket];
    table->buckets[bucket] = fresh;
    return 1;
}

const IntelNode *search(const HashTable *table, const char *key) {
    if (table == NULL || key == NULL) return NULL;

    for (const Keyword *word = table->buckets[hash(key)]; word != NULL; word = word->next)
        if (strcmp(word->key, key) == 0) return word->reports;
    return NULL;
}

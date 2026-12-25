#ifndef TRILOGY_TEST_H
#define TRILOGY_TEST_H
#include <stdio.h>

typedef struct {
    int id;
    const char *name;
    const char *alias;
    int (*run)(void);
} Test;

typedef struct {
    const char *name;
    const Test *cases;
    size_t count;
} Suite;

#define EXPECT(expr) do { \
    if (!(expr)) { \
        printf("  %s 第 %d 行未通过  %s\n", __FILE__, __LINE__, #expr); \
        return 0; \
    } \
} while (0)
#endif

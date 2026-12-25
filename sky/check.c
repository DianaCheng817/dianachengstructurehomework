/* 公共测试入口。用 -DONLY=模块名 时只链接指定模块。 */
#include "test.h"
#include <string.h>

#ifdef ONLY
#define SUITE_NAME(module) module##_suite
#define SUITE_FOR(module) SUITE_NAME(module)
extern const Suite SUITE_FOR(ONLY);
static const Suite *const suites[] = {&SUITE_FOR(ONLY)};
#else
extern const Suite linked_list_suite, queue_suite, stack_suite, tree_suite;
extern const Suite graph_suite, sort_suite, search_suite;
static const Suite *const suites[] = {
    &linked_list_suite, &queue_suite, &stack_suite, &tree_suite,
    &graph_suite, &sort_suite, &search_suite
};
#endif

static int selected(const char *arg, const Suite *suite, const Test *test) {
    if (!arg || !strcmp(arg, suite->name) || !strcmp(arg, test->name)
             || !strcmp(arg, test->alias)) return 1;
    char number[16], chapter[24];
    snprintf(number, sizeof number, "%02d", test->id);
    /* 保持重编号前每一章的测试集合，客栈与药铺在第二章，山腰选做题仍在第一章。 */
    int chapter_no = test->id>=6 && test->id<=8 ? 2 :
                     test->id<=12 || test->id==32 ? 1 : test->id<=21 ? 2 : 3;
    snprintf(chapter, sizeof chapter, "chapter%d", chapter_no);
    return !strcmp(arg, number) || !strcmp(arg, chapter)
           || (test->id < 10 && !strcmp(arg, number + 1));
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--probe")) return 0;
    /* 即使学生函数超时或崩溃，也能读到最后开始的测试组。 */
    setvbuf(stdout, NULL, _IONBF, 0);
    int ran=0, passed=0;
    const char *arg = argc > 1 ? argv[1] : NULL;
    for (size_t i=0; i<sizeof suites/sizeof suites[0]; i++) {
        const Suite *suite=suites[i];
        for (size_t j=0; j<suite->count; j++) {
            const Test *test=&suite->cases[j];
            if (!selected(arg, suite, test)) continue;
            printf("%-12s %02d %-18s ", suite->name, test->id, test->name);
            int ok=test->run();
            puts(ok ? "通过" : "未通过");
            ran++;
            passed+=ok;
        }
    }
    if (!ran) {
        puts("当前编译的模块中没有匹配项。可指定模块名、题号、函数名或 chapter1..chapter3。");
        return 2;
    }
    printf("通过 %d / %d\n", passed, ran);
    return passed!=ran;
}

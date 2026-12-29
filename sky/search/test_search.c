#include "search.h"
#include "../test.h"
#include <string.h>

static int hint_case(const char *secret, const char *guess, const char *expected) {
    char a[1001], b[1001], out[HINT_CAP + 1];
    strcpy(a, secret);
    strcpy(b, guess);
    memset(out, '?', sizeof out);
    get_hint(a, b, out);
    if (memcmp(a, secret, strlen(secret)+1) || memcmp(b, guess, strlen(guess)+1)) {
        puts("  期望保留谜底和猜测的原始内容。");
        return 0;
    }
    if (out[HINT_CAP] != '?' || !memchr(out, '\0', HINT_CAP)) {
        puts("  期望在 HINT_CAP 字节内写入完整字符串和结尾的空字符。");
        return 0;
    }
    if (strcmp(out, expected)) {
        if (strlen(secret) <= 12) printf("  谜底 %s，猜测 %s，", secret, guess);
        else printf("  长度 %zu，", strlen(secret));
        printf("期望 %s，实际 %s\n", expected, out[0] ? out : "为空");
        return 0;
    }
    return 1;
}

static int test_hint(void) {
    puts("\n  1/8 同位与错位");
    EXPECT(hint_case("1807","7810","1A3B"));
    puts("  2/8 重复数字先计阳");
    EXPECT(hint_case("1123","0111","1A1B"));
    EXPECT(hint_case("1111","1112","3A0B"));
    EXPECT(hint_case("1222","2122","2A2B"));
    puts("  3/8 完全猜中或完全不符");
    EXPECT(hint_case("1234","1234","4A0B"));
    EXPECT(hint_case("1234","5678","0A0B"));
    puts("  4/8 每一位只能使用一次");
    EXPECT(hint_case("1122","2211","0A4B"));
    EXPECT(hint_case("0123","4000","0A1B"));
    EXPECT(hint_case("4000","0123","0A1B"));
    puts("  5/8 首位为零和单个数字");
    EXPECT(hint_case("0000","0000","4A0B"));
    EXPECT(hint_case("0001","1000","2A2B"));
    EXPECT(hint_case("0","0","1A0B"));
    EXPECT(hint_case("9","0","0A0B"));
    puts("  6/8 长度变化与多位计数");
    EXPECT(hint_case("110","001","0A2B"));
    EXPECT(hint_case("010101010101","101010101010","0A12B"));
    puts("  7/8 长度上限");
    char a[1001], b[1001];
    for (int i=0; i<1000; ++i) {
        a[i] = i%2 ? '7' : '3';
        b[i] = i%2 ? '3' : '7';
    }
    a[1000]=b[1000]='\0';
    EXPECT(hint_case(a,a,"1000A0B"));
    EXPECT(hint_case(a,b,"0A1000B"));
    puts("  8/8 可重现的随机长串与连续调用");
    uint32_t seed = 299;
    for (int i=0; i<1000; ++i) {
        seed = seed*1664525u + 1013904223u;
        a[i] = '0' + (seed>>16)%10;
        seed = seed*1664525u + 1013904223u;
        b[i] = '0' + (seed>>16)%10;
    }
    EXPECT(hint_case(a,b,"93A863B"));
    EXPECT(hint_case("0","8","0A0B"));
    return 1;
}

static const Test cases[] = {
    {12, "get_hint", "guess", test_hint},
};

const Suite search_suite = {"search", cases, sizeof cases / sizeof cases[0]};

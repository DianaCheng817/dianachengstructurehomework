#include "search.h"
#include <stdio.h>

/* 查找与集合。在此实现接口，可添加 static 辅助函数。返回 int 的接口用 -2 表示尚未完成。 */

/* 12 公山梦的游戏。先配对同位同值（阳 A），再把剩下数字按值一对一配对（阴 B）。
   计数用 10 个桶，O(n) 时间、O(1) 空间，不修改输入。 */
void get_hint(const char *secret, const char *guess, char result[]) {
    if (result == NULL) return;

    int a = 0, b = 0;
    int left_secret[10] = {0}, left_guess[10] = {0};

    for (int i = 0; secret[i] != '\0' && guess[i] != '\0'; ++i) {
        if (secret[i] == guess[i]) {
            ++a;                                  /* 同位同值，记阳 */
        } else {
            ++left_secret[secret[i] - '0'];        /* 剩余数字按值入桶 */
            ++left_guess[guess[i] - '0'];
        }
    }
    for (int d = 0; d < 10; ++d)
        b += left_secret[d] < left_guess[d] ? left_secret[d] : left_guess[d];  /* 同值异位，记阴 */

    snprintf(result, HINT_CAP, "%dA%dB", a, b);    /* 零也照写 */
}

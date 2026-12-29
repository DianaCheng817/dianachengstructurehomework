#ifndef TRILOGY_SEARCH_H
#define TRILOGY_SEARCH_H
#include <stdint.h>

/* 查找与集合。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */

/* 12 公山梦的游戏。secret 是谜底，guess 是猜测。两串等长，长度为 1..1000，
   只含 '0'..'9'，可重复，首位可为 '0'。先配对同位同值的数字，记为阳 A。
   在剩余数字中尽可能一一配对同值异位的数字，记为阴 B。每一位至多使用一次。
   将阳数、A、阴数、B 依次写成以 '\0' 结尾的字符串，即使为零也要写出。
   例："1123" 和 "0111" 得 "1A1B"。调用方提供 HINT_CAP 字节，不修改输入。
   时间 O(n)，额外空间 O(1)。游戏中 n 为 4，测试中长度可变。 */
enum { HINT_CAP = 11 };
void get_hint(const char *secret, const char *guess, char result[]);

#endif

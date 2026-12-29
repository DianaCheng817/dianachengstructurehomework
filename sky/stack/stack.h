#ifndef TRILOGY_STACK_H
#define TRILOGY_STACK_H
#include <stdint.h>

/* 栈与递归。下标从 0 开始，输入合法，输出区容量充足，输入输出不重叠。
   未另行注明时，序列长度和树结点数最多 256。具体要求见各题。 */

/* 06 客栈十二级。每步可走一级或两级，顺序不同算不同走法。
   返回恰好走完 n 级的走法数，0 级有一种走法。0 <= n <= 15。
   用递归实现，可递归调用自己或使用递归辅助函数。 */
int stair_ways(int n);

/* 07 山路四十级。规则相同，0 <= n <= 40。保留上题的实现。
   改用非递归循环，时间 O(n)，额外空间 O(1)，整组测试限时 1 秒。
   不可调用递归函数。各次调用独立，不假定输入顺序。 */
int stair_ways_fast(int n);

/* 11 未了的心愿。data[0] 为最早的任务，data[size-1] 是当前任务。
   输入栈合法，任务编号 1..TASK_MAX_ID，栈内编号互异。完成与接取是一次操作。
   done=0 不完成任务，否则只能完成当前栈顶。next[0..n) 按先做至后做排列，
   优先于原来留下的任务。n=0 时 next 可以为 NULL。输入数组不与栈重叠。
   新编号不得重复，也不得与操作前的任务重复（包括本次完成的任务）。
   成功返回新栈顶，空栈返回 0。s 为空、参数非法、完成顺序错误、重复或
   更新后超过容量时，返回 -1 且整个栈保持原样。时间 O(size+n)，可用编号表。 */
enum { TASK_CAP = 16, TASK_MAX_ID = 64 };
typedef struct { int data[TASK_CAP], size; } TaskStack;
int update_tasks(TaskStack *s, int done, const int next[], int n);

#endif

/*
 * tests/remote_selftest.c —— 加分项「远程命令」自测（组长维护）
 *   覆盖：add-remote / rm-remote / push / fetch / pull
 *   以及 getRemotePath / copyCommitAndAncestors / copyBlob 的落地效果。
 *
 * 用法（在 gitlet/ 目录下）：
 *     gcc -B "C:/Program Files (x86)/CodeBlocks/MinGW/bin/" -std=c11 -Wall -Wextra \
 *         -o selftest_r.exe tests/remote_selftest.c gitlet.c
 *     .\selftest_r.exe
 *
 * 说明：本地仓库 local/ 与「远端」仓库 remote/ 都真实存在，
 *       远程传输就是按哈希拷 commits/ 与 blobs/，所以直接查对方磁盘验证。
 */

#include "../gitlet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define CHDIR(p) _chdir(p)
#define SEPCH '\\'
#else
#include <unistd.h>
#define CHDIR(p) chdir(p)
#define SEPCH '/'
#endif

static int failures;

static void check(int cond, const char *msg)
{
    if (cond) {
        printf("[PASS] %s\n", msg);
    } else {
        printf("[FAIL] %s\n", msg);
        failures++;
    }
}

/* 每次跑之前清掉上次留下的测试目录，避免残留状态造成假失败 */
static void wipeTestDir(const char *p)
{
    char cmd[MAX_PATH_LEN + 64];
#ifdef _WIN32
    snprintf(cmd, sizeof(cmd), "cmd /c rmdir /s /q \"%s\" > nul 2>&1", p);
#else
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", p);
#endif
    system(cmd);
}

/* 在 <gitlet_dir>/branches.txt 里找 "分支名 " 开头的一行 */
static int branchListed(const char *gitlet_dir, const char *branch)
{
    static char content[8192];
    char path[MAX_PATH_LEN * 2];
    char needle[MAX_NAME_LEN + 8];

    snprintf(path, sizeof(path), "%s%cbranches.txt", gitlet_dir, SEPCH);
    if (readFileContent(path, content, sizeof(content)) <= 0) return 0;
    snprintf(needle, sizeof(needle), "\n%s ", branch);
    if (strncmp(content, needle + 1, strlen(needle) - 1) == 0) return 1; /* 文件第一行 */
    return strstr(content, needle) != NULL;
}

/* 判断 <gitlet_dir>/<sub>/<hash> 是否存在 */
static int objectInDir(const char *gitlet_dir, const char *sub, const char *hash)
{
    char path[MAX_PATH_LEN * 2];
    snprintf(path, sizeof(path), "%s%c%s%c%s", gitlet_dir, SEPCH, sub, SEPCH, hash);
    return fileExists(path);
}

int main(void)
{
    Commit *head;
    char head_hash[HASH_LEN + 1];
    char remote_path[MAX_PATH_LEN];

    wipeTestDir("_selftest_r_tmp");
    createDirectory("_selftest_r_tmp");
    if (CHDIR("_selftest_r_tmp") != 0) {
        printf("[FAIL] cannot chdir into _selftest_r_tmp\n");
        return 1;
    }
    head = (Commit *)malloc(sizeof(Commit));
    if (!head) return 1;

    /* ---------- 两个真实仓库：local/ 与 remote/ ---------- */
    createDirectory("local");
    createDirectory("remote");
    if (CHDIR("local") != 0 || gitletInit() != 0) {
        printf("[FAIL] local repo init\n");
        return 1;
    }
    writeFileContent("a.txt", "alpha\n", 6);
    if (gitletAdd("a.txt") != 0 || gitletCommit("local one") != 0) {
        printf("[FAIL] local first commit\n");
        return 1;
    }
    check(getHeadCommit(head) == 0, "local 有 HEAD 提交");
    strncpy(head_hash, head->hash, HASH_LEN);
    head_hash[HASH_LEN] = '\0';

    /* ---------- add-remote ---------- */
    check(gitletAddRemote("origin", "../nope/.gitlet") != 0, "add-remote 拒绝不存在的目录");
    check(CHDIR("../remote") == 0 && gitletInit() == 0, "remote repo init");
    check(CHDIR("../local") == 0, "回到 local");
    check(gitletAddRemote("origin", "../remote/.gitlet") == 0, "add-remote 成功");
    check(gitletAddRemote("origin", "../remote/.gitlet") != 0, "重名 remote 被拒绝");
    check(getRemotePath("origin", remote_path) == 0, "getRemotePath 能查回登记路径");

    /* ---------- push ---------- */
    check(gitletPush("nope", "master") != 0, "push 未知 remote 报错");
    check(gitletPush("origin", "master") == 0, "push 成功");
    check(branchListed("../remote/.gitlet", "master"), "远端 branches.txt 出现 master");
    check(objectInDir("../remote/.gitlet", "commits", head_hash), "远端收到提交对象");
    check(objectInDir("../remote/.gitlet", "blobs", head->file_hashes[0]), "远端收到 blob 对象");
    check(gitletPush("origin", "master") == 0, "重复 push 幂等（无新对象也成功）");

    /* ---------- fetch / pull ---------- */
    check(CHDIR("../remote") == 0, "跳到 remote 工作区");
    check(gitletAddRemote("up", "../local/.gitlet") == 0, "remote 端登记 up");
    check(gitletFetch("up", "nosuchbranch") != 0, "fetch 不存在的分支报错");
    check(gitletFetch("up", "master") == 0, "fetch 成功");
    check(branchListed(".gitlet", "up/master"), "fetch 后本地多出 up/master 分支");
    check(objectInDir(".gitlet", "commits", head_hash), "fetch 收到提交对象");
    check(gitletReset(head_hash) == 0, "reset 把工作区同步到远端提交");
    check(gitletPull("up", "master") == 0, "pull 成功（远端已是祖先）");
    check(gitletRmRemote("up") == 0, "rm-remote 成功");
    check(gitletRmRemote("up") != 0, "重复 rm-remote 报错");

    free(head);
    printf("\n==== 远程命令自测结束：%d 项失败 ====\n", failures);
    return failures;
}

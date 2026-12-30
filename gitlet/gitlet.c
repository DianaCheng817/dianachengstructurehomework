#include "gitlet.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR_ONE(p) _mkdir(p)
#define GETCWD(b, n) _getcwd((b), (n))
#define SEP '\\'
#else
#include <unistd.h>
#define MKDIR_ONE(p) mkdir((p), 0777)
#define GETCWD(b, n) getcwd((b), (n))
#define SEP '/'
#endif

/* ============================================================
 * 文件分区（组员请只改自己那一段）：
 *   0. 内部小工具
 *   1. 工具层                —— 组长
 *   2. 仓库层 / 序列化        —— 组长
 *   3. 图算法                —— 组长
 *   4. blob 与工作区同步      —— 组长
 *   5. 命令层 init           —— 组长
 *   6. 命令层 add..status    —— 组员 B（只留 TODO 骨架）
 *   7. 命令层 branch..merge  —— 组长已实现（原组员 C 的编码任务，组长承担）
 *   8. 远程命令（加分项）     —— 组长已实现
 * ============================================================ */

/* ==================== 0. 内部小工具 ==================== */

static void copyStr(char *dst, size_t size, const char *src)
{
    if (size == 0) return;
    strncpy(dst, src ? src : "", size - 1);
    dst[size - 1] = '\0';
}

static void gitletPath(char *out, size_t size, const char *sub)
{
    snprintf(out, size, "%s%c%s", GITLET_DIR, SEP, sub);
}

/* 哈希集合（用于祖先遍历去重） */
typedef struct {
    char (*items)[HASH_LEN + 1];
    int count;
    int cap;
} HashSet;

static int setInit(HashSet *s, int cap)
{
    s->items = (char (*)[HASH_LEN + 1])malloc((size_t)cap * (size_t)(HASH_LEN + 1));
    if (!s->items) return -1;
    s->count = 0;
    s->cap = cap;
    return 0;
}

static void setFree(HashSet *s)
{
    if (!s->items) return;
    free(s->items);
    s->items = NULL;
    s->count = 0;
    s->cap = 0;
}

static bool setHas(const HashSet *s, const char *h)
{
    int i;
    for (i = 0; i < s->count; ++i) {
        if (strcmp(s->items[i], h) == 0) return true;
    }
    return false;
}

static int setAdd(HashSet *s, const char *h)
{
    if (setHas(s, h)) return 0;
    if (s->count >= s->cap) {
        int ncap = s->cap > 0 ? s->cap * 2 : 64;
        char (*tmp)[HASH_LEN + 1] =
            (char (*)[HASH_LEN + 1])realloc(s->items, (size_t)ncap * (size_t)(HASH_LEN + 1));
        if (!tmp) return -1;
        s->items = tmp;
        s->cap = ncap;
    }
    copyStr(s->items[s->count], HASH_LEN + 1, h);
    s->count++;
    return 0;
}

/* 计算提交哈希（消息|时间|父|合并父|盐），撞车自动换盐；B、C 都可以直接用 */
static void computeCommitHash(Commit *c)
{
    char buf[MAX_MESSAGE_LEN + 128];
    int attempt;

    for (attempt = 0; attempt < 100; ++attempt) {
        snprintf(buf, sizeof(buf), "%s|%ld|%s|%s|%d", c->message, c->timestamp,
                 c->parent_hash[0] ? c->parent_hash : "-",
                 c->merge_parent_hash[0] ? c->merge_parent_hash : "-", attempt);
        computeHash(buf, c->hash);
        if (!commitExists(c->hash)) break;
    }
}

/* ==================== 1. 工具层 ==================== */

void computeHashBytes(const unsigned char *data, size_t len, char *output)
{
    uint32_t h = 5381u;
    size_t i;
    for (i = 0; i < len; ++i) {
        h = h * 33u + (uint32_t)data[i];
    }
    sprintf(output, "%08x", (unsigned)h);
}

void computeHash(const char *str, char *output)
{
    computeHashBytes((const unsigned char *)str, strlen(str), output);
}

int hashFile(const char *filepath, char *output)
{
    FILE *fp;
    uint32_t h = 5381u;
    unsigned char buf[4096];
    size_t n, i;

    fp = fopen(filepath, "rb");
    if (!fp) return -1;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        for (i = 0; i < n; ++i) h = h * 33u + (uint32_t)buf[i];
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    sprintf(output, "%08x", (unsigned)h);
    return 0;
}

int readFileContent(const char *filepath, char *content, size_t max_size)
{
    FILE *fp;
    size_t n;

    if (max_size == 0) return -1;
    fp = fopen(filepath, "rb");
    if (!fp) return -1;
    n = fread(content, 1, max_size - 1, fp);
    if (ferror(fp)) {
        fclose(fp);
        content[0] = '\0';
        return -1;
    }
    content[n] = '\0';
    fclose(fp);
    return (int)n;
}

int writeFileContent(const char *filepath, const char *content, size_t size)
{
    FILE *fp;

    if (ensureParentDir(filepath) != 0) return -1;
    fp = fopen(filepath, "wb");
    if (!fp) return -1;
    if (size > 0 && fwrite(content, 1, size, fp) != size) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return 0;
}

bool fileExists(const char *filepath)
{
    struct stat st;
    if (!filepath || !filepath[0]) return false;
    return stat(filepath, &st) == 0 && !(st.st_mode & S_IFDIR);
}

bool dirExists(const char *dirpath)
{
    struct stat st;
    if (!dirpath || !dirpath[0]) return false;
    return stat(dirpath, &st) == 0 && (st.st_mode & S_IFDIR) != 0;
}

int createDirectory(const char *dirpath)
{
    char tmp[MAX_PATH_LEN * 2];
    size_t len, i;

    if (!dirpath || !dirpath[0]) return -1;
    if (dirExists(dirpath)) return 0;
    copyStr(tmp, sizeof(tmp), dirpath);
    normalizePath(tmp);
    len = strlen(tmp);

    for (i = 1; i < len; ++i) {
        if (tmp[i] != SEP) continue;
        if (i == 2 && tmp[1] == ':') continue; /* 跳过 "C:\" 这种盘符 */
        tmp[i] = '\0';
        if (!dirExists(tmp)) {
            if (MKDIR_ONE(tmp) != 0 && errno != EEXIST) return -1;
        }
        tmp[i] = SEP;
    }
    if (MKDIR_ONE(tmp) != 0 && errno != EEXIST) return -1;
    return 0;
}

int ensureParentDir(const char *filepath)
{
    char tmp[MAX_PATH_LEN * 2];
    char *p;
    size_t i;

    copyStr(tmp, sizeof(tmp), filepath);
    normalizePath(tmp);
    p = NULL;
    for (i = 0; tmp[i] != '\0'; ++i) {
        if (tmp[i] == SEP) p = tmp + i;
    }
    if (!p) return 0;
    *p = '\0';
    if (!tmp[0]) return 0;
    return createDirectory(tmp);
}

int deleteFile(const char *filepath)
{
    if (!filepath || !filepath[0]) return -1;
    if (!fileExists(filepath)) return 0;
    return remove(filepath) == 0 ? 0 : -1;
}

int copyFile(const char *src, const char *dst)
{
    FILE *in, *out;
    unsigned char buf[4096];
    size_t n;

    if (!fileExists(src)) return -1;
    if (ensureParentDir(dst) != 0) return -1;
    in = fopen(src, "rb");
    if (!in) return -1;
    out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in);
            fclose(out);
            return -1;
        }
    }
    if (ferror(in)) {
        fclose(in);
        fclose(out);
        return -1;
    }
    fclose(in);
    fclose(out);
    return 0;
}

int copyDirectory(const char *src, const char *dst)
{
    DIR *d;
    struct dirent *e;
    char spath[MAX_PATH_LEN * 2], dpath[MAX_PATH_LEN * 2];

    d = opendir(src);
    if (!d) return -1;
    if (createDirectory(dst) != 0) {
        closedir(d);
        return -1;
    }
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        joinPath(spath, sizeof(spath), src, e->d_name);
        joinPath(dpath, sizeof(dpath), dst, e->d_name);
        if (dirExists(spath)) {
            if (copyDirectory(spath, dpath) != 0) {
                closedir(d);
                return -1;
            }
        } else if (copyFile(spath, dpath) != 0) {
            closedir(d);
            return -1;
        }
    }
    closedir(d);
    return 0;
}

int getWorkingFiles(char files[][MAX_PATH_LEN], int max_count)
{
    DIR *d;
    struct dirent *e;
    int n = 0;

    d = opendir(".");
    if (!d) return -1;
    while ((e = readdir(d)) != NULL && n < max_count) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (strcmp(e->d_name, GITLET_DIR) == 0) continue;
        if (dirExists(e->d_name)) continue; /* 只取顶层普通文件 */
        copyStr(files[n], MAX_PATH_LEN, e->d_name);
        n++;
    }
    closedir(d);
    return n;
}

void normalizePath(char *path)
{
    size_t i;
#ifdef _WIN32
    for (i = 0; path[i] != '\0'; ++i) {
        if (path[i] == '/') path[i] = '\\';
    }
#else
    (void)i;
#endif
}

void joinPath(char *out, size_t out_size, const char *dir, const char *name)
{
    char tmp[MAX_PATH_LEN * 2];

    if (!name || !name[0]) {
        copyStr(out, out_size, dir);
        return;
    }
    /* 先拼到临时缓冲再拷出：允许 out 与 dir 是同一块内存（常见写法 joinPath(p, n, p, name)） */
    snprintf(tmp, sizeof(tmp), "%s%c%s", dir, SEP, name);
    normalizePath(tmp);
    copyStr(out, out_size, tmp);
}

const char *pathBaseName(const char *path)
{
    const char *p = path;
    const char *base = path;
    while (*p) {
        if (*p == '/' || *p == '\\') base = p + 1;
        ++p;
    }
    return base;
}

bool sameName(const char *a, const char *b)
{
    if (!a || !b) return false;
    return strcmp(pathBaseName(a), pathBaseName(b)) == 0;
}

/* ==================== 2. 仓库层 / 序列化 ==================== */

bool repoExists(void)
{
    return fileExists(BRANCHES_FILE);
}

int findBranch(const Repository *repo, const char *name)
{
    int i;
    for (i = 0; i < repo->branch_count; ++i) {
        if (strcmp(repo->branches[i].name, name) == 0) return i;
    }
    return -1;
}

int stagingHasAdded(const StagingArea *st, const char *path)
{
    int i;
    for (i = 0; i < st->added_count; ++i) {
        if (sameName(st->added_files[i], path)) return i;
    }
    return -1;
}

int stagingHasRemoved(const StagingArea *st, const char *path)
{
    int i;
    for (i = 0; i < st->removed_count; ++i) {
        if (sameName(st->removed_files[i], path)) return i;
    }
    return -1;
}

int commitFindFile(const Commit *commit, const char *path)
{
    int i;
    for (i = 0; i < commit->file_count; ++i) {
        if (sameName(commit->files[i], path)) return i;
    }
    return -1;
}

int loadRepository(Repository *repo)
{
    FILE *fp;
    char line[MAX_LINE_LEN];
    char name[MAX_NAME_LEN + 1];
    char hash[HASH_LEN + 1];

    if (!repo) return -1;
    memset(repo, 0, sizeof(*repo));
    if (GETCWD(repo->work_dir, sizeof(repo->work_dir)) == NULL) {
        repo->work_dir[0] = '\0';
    }

    fp = fopen(BRANCHES_FILE, "r");
    if (!fp) return -1; /* .gitlet 未初始化 */
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "current ", 8) == 0) {
            sscanf(line + 8, "%128s", name);
            copyStr(repo->current_branch, sizeof(repo->current_branch), name);
        } else if (sscanf(line, "%128s %8s", name, hash) == 2) {
            if (repo->branch_count < MAX_BRANCHES) {
                copyStr(repo->branches[repo->branch_count].name, MAX_NAME_LEN + 1, name);
                copyStr(repo->branches[repo->branch_count].head_hash, HASH_LEN + 1, hash);
                repo->branch_count++;
            }
        }
    }
    fclose(fp);

    fp = fopen(STAGING_FILE, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            if (strncmp(line, "add ", 4) == 0) {
                char path[MAX_PATH_LEN];
                char *nl;
                sscanf(line + 4, "%8s", hash);
                copyStr(path, sizeof(path), line + 4 + (int)strlen(hash));
                while (path[0] == ' ') memmove(path, path + 1, strlen(path));
                nl = strchr(path, '\n');
                if (nl) *nl = '\0';
                if (path[0] && repo->staging.added_count < MAX_FILES) {
                    copyStr(repo->staging.added_hashes[repo->staging.added_count], HASH_LEN + 1, hash);
                    copyStr(repo->staging.added_files[repo->staging.added_count], MAX_PATH_LEN, path);
                    repo->staging.added_count++;
                }
            } else if (strncmp(line, "rm ", 3) == 0) {
                char path[MAX_PATH_LEN];
                char *nl;
                copyStr(path, sizeof(path), line + 3);
                nl = strchr(path, '\n');
                if (nl) *nl = '\0';
                if (path[0] && repo->staging.removed_count < MAX_FILES) {
                    copyStr(repo->staging.removed_files[repo->staging.removed_count], MAX_PATH_LEN, path);
                    repo->staging.removed_count++;
                }
            }
        }
        fclose(fp);
    }

    fp = fopen(REMOTES_FILE, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            char path[MAX_PATH_LEN];
            char *nl;
            if (sscanf(line, "%128s %255s", name, path) != 2) continue;
            nl = strchr(path, '\n');
            if (nl) *nl = '\0';
            if (repo->remote_count < MAX_REMOTES) {
                copyStr(repo->remotes[repo->remote_count].name, MAX_NAME_LEN + 1, name);
                copyStr(repo->remotes[repo->remote_count].path, MAX_PATH_LEN, path);
                repo->remote_count++;
            }
        }
        fclose(fp);
    }
    return 0;
}

int saveRepository(const Repository *repo)
{
    FILE *fp;
    int i;

    if (!repo) return -1;
    if (createDirectory(GITLET_DIR) != 0) return -1;

    fp = fopen(BRANCHES_FILE, "w");
    if (!fp) return -1;
    fprintf(fp, "current %s\n", repo->current_branch);
    for (i = 0; i < repo->branch_count; ++i) {
        fprintf(fp, "%s %s\n", repo->branches[i].name, repo->branches[i].head_hash);
    }
    fclose(fp);

    if (createDirectory(STAGING_DIR) != 0) return -1;
    fp = fopen(STAGING_FILE, "w");
    if (!fp) return -1;
    for (i = 0; i < repo->staging.added_count; ++i) {
        fprintf(fp, "add %s %s\n", repo->staging.added_hashes[i], repo->staging.added_files[i]);
    }
    for (i = 0; i < repo->staging.removed_count; ++i) {
        fprintf(fp, "rm %s\n", repo->staging.removed_files[i]);
    }
    fclose(fp);

    if (createDirectory(REMOTES_DIR) != 0) return -1;
    fp = fopen(REMOTES_FILE, "w");
    if (!fp) return -1;
    for (i = 0; i < repo->remote_count; ++i) {
        fprintf(fp, "%s %s\n", repo->remotes[i].name, repo->remotes[i].path);
    }
    fclose(fp);
    return 0;
}

int saveCommit(const Commit *commit)
{
    FILE *fp;
    char path[MAX_PATH_LEN * 2];
    int i;

    if (!commit || strlen(commit->hash) != HASH_LEN) return -1;
    if (createDirectory(COMMITS_DIR) != 0) return -1;
    gitletPath(path, sizeof(path), "commits");
    joinPath(path, sizeof(path), path, commit->hash);

    fp = fopen(path, "w");
    if (!fp) return -1;
    fprintf(fp, "hash:%s\n", commit->hash);
    fprintf(fp, "parent:%s\n", commit->parent_hash[0] ? commit->parent_hash : "-");
    fprintf(fp, "merge:%s\n", commit->merge_parent_hash[0] ? commit->merge_parent_hash : "-");
    fprintf(fp, "date:%ld\n", commit->timestamp);
    fprintf(fp, "message:%s\n", commit->message);
    fprintf(fp, "files:%d\n", commit->file_count);
    for (i = 0; i < commit->file_count; ++i) {
        fprintf(fp, "file:%s %s\n", commit->file_hashes[i], commit->files[i]);
    }
    fclose(fp);
    return 0;
}

int loadCommit(const char *commit_hash, Commit *commit)
{
    FILE *fp;
    char path[MAX_PATH_LEN * 2];
    char line[MAX_LINE_LEN];
    char dir[MAX_PATH_LEN * 2];

    if (!commit || !commit_hash || strlen(commit_hash) != HASH_LEN) return -1;
    gitletPath(dir, sizeof(dir), "commits");
    joinPath(path, sizeof(path), dir, commit_hash);

    fp = fopen(path, "r");
    if (!fp) return -1;
    memset(commit, 0, sizeof(*commit));
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "hash:", 5) == 0) {
            char *nl = strchr(line + 5, '\n');
            if (nl) *nl = '\0';
            copyStr(commit->hash, HASH_LEN + 1, line + 5);
        } else if (strncmp(line, "parent:", 7) == 0) {
            char *nl = strchr(line + 7, '\n');
            if (nl) *nl = '\0';
            if (strcmp(line + 7, "-") != 0) copyStr(commit->parent_hash, HASH_LEN + 1, line + 7);
        } else if (strncmp(line, "merge:", 6) == 0) {
            char *nl = strchr(line + 6, '\n');
            if (nl) *nl = '\0';
            if (strcmp(line + 6, "-") != 0) copyStr(commit->merge_parent_hash, HASH_LEN + 1, line + 6);
        } else if (strncmp(line, "date:", 5) == 0) {
            commit->timestamp = strtol(line + 5, NULL, 10);
        } else if (strncmp(line, "message:", 8) == 0) {
            char *nl = strchr(line + 8, '\n');
            if (nl) *nl = '\0';
            copyStr(commit->message, MAX_MESSAGE_LEN + 1, line + 8);
        } else if (strncmp(line, "files:", 6) == 0) {
            /* 只是提示数量，真实数量以读到的 file: 行为准 */
            commit->file_count = 0;
        } else if (strncmp(line, "file:", 5) == 0) {
            char *p = line + 5;
            char *nl;
            if (commit->file_count >= MAX_FILES) continue;
            copyStr(commit->file_hashes[commit->file_count], HASH_LEN + 1, p);
            p += HASH_LEN;
            while (*p == ' ') ++p;
            nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            copyStr(commit->files[commit->file_count], MAX_PATH_LEN, p);
            commit->file_count++;
        }
    }
    fclose(fp);
    return 0;
}

bool commitExists(const char *commit_hash)
{
    char dir[MAX_PATH_LEN * 2];
    char path[MAX_PATH_LEN * 2];

    if (!commit_hash || strlen(commit_hash) != HASH_LEN) return false;
    gitletPath(dir, sizeof(dir), "commits");
    joinPath(path, sizeof(path), dir, commit_hash);
    return fileExists(path);
}

int getHeadCommit(Commit *commit)
{
    Repository *repo;
    int idx;
    int rc = -1;

    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        free(repo);
        return -1;
    }
    idx = findBranch(repo, repo->current_branch);
    if (idx >= 0 && repo->branches[idx].head_hash[0]) {
        rc = loadCommit(repo->branches[idx].head_hash, commit);
    }
    free(repo);
    return rc;
}

/* ==================== 3. 图算法 ==================== */

static void pushNew(HashSet *visited, HashSet *queue, const char *h)
{
    if (!h || !h[0]) return;
    if (setHas(visited, h)) return;
    if (setAdd(visited, h) != 0) return;
    setAdd(queue, h);
}

bool isAncestor(const char *ancestor_hash, const char *commit_hash)
{
    HashSet visited, queue;
    Commit *c;
    int head = 0;
    bool found = false;

    if (!ancestor_hash || !commit_hash) return false;
    if (strcmp(ancestor_hash, commit_hash) == 0) return true;
    if (!commitExists(commit_hash) || !commitExists(ancestor_hash)) return false;

    c = (Commit *)malloc(sizeof(Commit));
    if (!c) return false;
    if (setInit(&visited, 64) != 0) {
        free(c);
        return false;
    }
    if (setInit(&queue, 64) != 0) {
        setFree(&visited);
        free(c);
        return false;
    }

    setAdd(&visited, commit_hash);
    setAdd(&queue, commit_hash);

    while (head < queue.count && !found) {
        if (loadCommit(queue.items[head], c) == 0) {
            if (strcmp(c->parent_hash, ancestor_hash) == 0) {
                found = true;
            } else if (strcmp(c->merge_parent_hash, ancestor_hash) == 0) {
                found = true;
            } else {
                pushNew(&visited, &queue, c->parent_hash);
                pushNew(&visited, &queue, c->merge_parent_hash);
            }
        }
        head++;
    }

    setFree(&queue);
    setFree(&visited);
    free(c);
    return found;
}

int findCommonAncestor(const char *commit1_hash, const char *commit2_hash, char *ancestor_hash)
{
    HashSet ancestors, visited, queue;
    Commit *c;
    int head = 0;
    int rc = -1;

    if (!commit1_hash || !commit2_hash || !ancestor_hash) return -1;
    c = (Commit *)malloc(sizeof(Commit));
    if (!c) return -1;
    if (setInit(&ancestors, 64) != 0) {
        free(c);
        return -1;
    }
    if (setInit(&visited, 64) != 0) {
        setFree(&ancestors);
        free(c);
        return -1;
    }
    if (setInit(&queue, 64) != 0) {
        setFree(&visited);
        setFree(&ancestors);
        free(c);
        return -1;
    }

    /* 第一步：收集 commit1 的全部祖先（含自身） */
    setAdd(&visited, commit1_hash);
    setAdd(&queue, commit1_hash);
    while (head < queue.count) {
        char cur[HASH_LEN + 1];
        copyStr(cur, sizeof(cur), queue.items[head]);
        setAdd(&ancestors, cur);
        if (loadCommit(cur, c) == 0) {
            pushNew(&visited, &queue, c->parent_hash);
            pushNew(&visited, &queue, c->merge_parent_hash);
        }
        head++;
    }

    /* 第二步：从 commit2 层序遍历，第一个落在 ancestors 里的就是最近公共祖先 */
    setFree(&visited);
    setFree(&queue);
    if (setInit(&visited, 64) != 0 || setInit(&queue, 64) != 0) {
        setFree(&ancestors);
        free(c);
        return -1;
    }
    head = 0;
    setAdd(&visited, commit2_hash);
    setAdd(&queue, commit2_hash);
    while (head < queue.count && rc != 0) {
        char cur[HASH_LEN + 1];
        copyStr(cur, sizeof(cur), queue.items[head]);
        if (setHas(&ancestors, cur)) {
            copyStr(ancestor_hash, HASH_LEN + 1, cur);
            rc = 0;
            break;
        }
        if (loadCommit(cur, c) == 0) {
            pushNew(&visited, &queue, c->parent_hash);
            pushNew(&visited, &queue, c->merge_parent_hash);
        }
        head++;
    }

    setFree(&queue);
    setFree(&visited);
    setFree(&ancestors);
    free(c);
    return rc;
}

int listAllCommits(char hashes[][HASH_LEN + 1], int max_count)
{
    DIR *d;
    struct dirent *e;
    long *times;
    Commit *c;
    int n = 0, i, j;

    if (!hashes || max_count <= 0) return -1;
    d = opendir(COMMITS_DIR);
    if (!d) return 0;
    times = (long *)malloc((size_t)max_count * sizeof(long));
    c = (Commit *)malloc(sizeof(Commit));
    if (!times || !c) {
        free(times);
        free(c);
        closedir(d);
        return -1;
    }

    while ((e = readdir(d)) != NULL && n < max_count) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (strlen(e->d_name) != HASH_LEN) continue;
        if (loadCommit(e->d_name, c) != 0) continue;
        copyStr(hashes[n], HASH_LEN + 1, e->d_name);
        times[n] = c->timestamp;
        n++;
    }
    closedir(d);

    /* 冒泡按时间从新到旧排序；时间相同按哈希降序，保证输出稳定 */
    for (i = 0; i < n - 1; ++i) {
        for (j = 0; j < n - 1 - i; ++j) {
            bool swap = false;
            if (times[j] < times[j + 1]) {
                swap = true;
            } else if (times[j] == times[j + 1] && strcmp(hashes[j], hashes[j + 1]) < 0) {
                swap = true;
            }
            if (swap) {
                char tmp[HASH_LEN + 1];
                long t;
                copyStr(tmp, sizeof(tmp), hashes[j]);
                copyStr(hashes[j], HASH_LEN + 1, hashes[j + 1]);
                copyStr(hashes[j + 1], HASH_LEN + 1, tmp);
                t = times[j];
                times[j] = times[j + 1];
                times[j + 1] = t;
            }
        }
    }

    free(times);
    free(c);
    return n;
}

/* ==================== 4. blob 与工作区同步 ==================== */

int saveBlobFromFile(const char *filepath, char *blob_hash)
{
    char dir[MAX_PATH_LEN * 2];
    char blob_path[MAX_PATH_LEN * 2];

    if (!fileExists(filepath)) return -1;
    if (hashFile(filepath, blob_hash) != 0) return -1;
    if (createDirectory(BLOBS_DIR) != 0) return -1;
    gitletPath(dir, sizeof(dir), "blobs");
    joinPath(blob_path, sizeof(blob_path), dir, blob_hash);
    if (!fileExists(blob_path)) {
        if (copyFile(filepath, blob_path) != 0) return -1;
    }
    return 0;
}

int restoreBlobToFile(const char *blob_hash, const char *filepath)
{
    char dir[MAX_PATH_LEN * 2];
    char blob_path[MAX_PATH_LEN * 2];

    if (!blob_hash || !filepath) return -1;
    gitletPath(dir, sizeof(dir), "blobs");
    joinPath(blob_path, sizeof(blob_path), dir, blob_hash);
    if (!fileExists(blob_path)) return -1;
    return copyFile(blob_path, filepath);
}

int clearWorkingDirectory(void)
{
    static char files[MAX_FILES][MAX_PATH_LEN];
    int n, i;

    n = getWorkingFiles(files, MAX_FILES);
    if (n < 0) return -1;
    for (i = 0; i < n; ++i) {
        if (deleteFile(files[i]) != 0) return -1;
    }
    return 0;
}

bool hasUncommittedChanges(void)
{
    Repository *repo;
    Commit *head;
    static char files[MAX_FILES][MAX_PATH_LEN];
    int n, i, idx;
    bool changed = false;

    repo = (Repository *)malloc(sizeof(Repository));
    head = (Commit *)malloc(sizeof(Commit));
    if (!repo || !head) {
        free(repo);
        free(head);
        return true;
    }

    if (loadRepository(repo) != 0) {
        free(repo);
        free(head);
        return true;
    }
    if (repo->staging.added_count > 0 || repo->staging.removed_count > 0) {
        free(repo);
        free(head);
        return true;
    }

    n = getWorkingFiles(files, MAX_FILES);
    if (getHeadCommit(head) != 0) {
        /* 尚无提交：工作区里还有文件就算有改动 */
        changed = n > 0;
        free(repo);
        free(head);
        return changed;
    }

    for (i = 0; i < n && !changed; ++i) {
        char h[HASH_LEN + 1];
        idx = commitFindFile(head, files[i]);
        if (idx < 0) {
            changed = true;
            break;
        }
        if (hashFile(files[i], h) != 0 || strcmp(h, head->file_hashes[idx]) != 0) {
            changed = true;
        }
    }
    if (!changed) {
        for (i = 0; i < head->file_count; ++i) {
            int j, found = 0;
            for (j = 0; j < n; ++j) {
                if (sameName(files[j], head->files[i])) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                changed = true;
                break;
            }
        }
    }

    free(repo);
    free(head);
    return changed;
}

/* ==================== 5. 命令层：组长已实现 ==================== */

int gitletInit(void)
{
    Repository *repo;

    if (repoExists()) {
        fprintf(stderr, "A Gitlet version-control system already exists in the current directory.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    memset(repo, 0, sizeof(*repo));

    if (createDirectory(GITLET_DIR) != 0 ||
        createDirectory(COMMITS_DIR) != 0 ||
        createDirectory(BLOBS_DIR) != 0 ||
        createDirectory(BRANCHES_DIR) != 0 ||
        createDirectory(STAGING_DIR) != 0 ||
        createDirectory(REMOTES_DIR) != 0) {
        fprintf(stderr, "Failed to create .gitlet directory structure.\n");
        free(repo);
        return -1;
    }

    copyStr(repo->current_branch, sizeof(repo->current_branch), "master");
    repo->branch_count = 0; /* 首次提交后才出现 master 分支指针 */
    if (saveRepository(repo) != 0) {
        fprintf(stderr, "Failed to write repository metadata.\n");
        free(repo);
        return -1;
    }
    free(repo);
    fprintf(stdout, "Initialized empty Gitlet repository in %s\n", GITLET_DIR);
    return 0;
}

/* ==================== 6. 命令层：组员 B ==================== */

/*
 * 组员 B 负责的 7 个命令：add / rm / commit / log / global-log / find / status。
 * 统一要求：成功返回 0；任何失败都 fprintf(stderr, ...) 后返回 -1。
 * Commit / Repository 体积超过 200 KB，一律 malloc，禁止放栈上。
 */

/* 打印单条提交的 log 块（log 与 global-log 共用） */
static void printCommitLog(const Commit *c)
{
    time_t t = (time_t)c->timestamp;
    struct tm *lt = localtime(&t);
    char timestr[64];

    if (lt != NULL) {
        strftime(timestr, sizeof(timestr), "%a %b %d %H:%M:%S %Y", lt);
    } else {
        copyStr(timestr, sizeof(timestr), "unknown");
    }
    fprintf(stdout, "===\n");
    fprintf(stdout, "commit %s\n", c->hash);
    fprintf(stdout, "Date: %s\n", timestr);
    if (c->merge_parent_hash[0] != '\0') {
        fprintf(stdout, "Merge: %s %s\n", c->parent_hash, c->merge_parent_hash);
    }
    fprintf(stdout, "%s\n\n", c->message);
}

/* 分配 listAllCommits 所需的二维哈希数组 */
static char (*allocCommitHashes(int cap))[HASH_LEN + 1]
{
    return (char (*)[HASH_LEN + 1])malloc((size_t)cap * (size_t)(HASH_LEN + 1));
}

/* qsort 比较器：字符串指针按字典序 */
static int cmpStrPtr(const void *a, const void *b)
{
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

/* 删除暂存区 added 数组中下标 idx 的条目 */
static void stagingRemoveAdded(StagingArea *st, int idx)
{
    int i;
    for (i = idx; i < st->added_count - 1; ++i) {
        copyStr(st->added_files[i], MAX_PATH_LEN, st->added_files[i + 1]);
        copyStr(st->added_hashes[i], HASH_LEN + 1, st->added_hashes[i + 1]);
    }
    st->added_count--;
}

/* 删除暂存区 removed 数组中下标 idx 的条目 */
static void stagingRemoveRemoved(StagingArea *st, int idx)
{
    int i;
    for (i = idx; i < st->removed_count - 1; ++i) {
        copyStr(st->removed_files[i], MAX_PATH_LEN, st->removed_files[i + 1]);
    }
    st->removed_count--;
}

/* 删除提交快照中下标 idx 的文件 */
static void snapshotRemoveFile(Commit *c, int idx)
{
    int i;
    for (i = idx; i < c->file_count - 1; ++i) {
        copyStr(c->files[i], MAX_PATH_LEN, c->files[i + 1]);
        copyStr(c->file_hashes[i], HASH_LEN + 1, c->file_hashes[i + 1]);
    }
    c->file_count--;
}

int gitletAdd(const char *filepath)
{
    Repository *repo;
    char path[MAX_PATH_LEN];
    char blob_hash[HASH_LEN + 1];
    int aidx, ridx, rc = -1;

    if (!filepath || !filepath[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    copyStr(path, sizeof(path), filepath);
    normalizePath(path);
    if (!fileExists(path)) {
        fprintf(stderr, "File does not exist.\n");
        return -1;
    }
    if (saveBlobFromFile(path, blob_hash) != 0) {
        fprintf(stderr, "Failed to save blob.\n");
        return -1;
    }

    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        goto add_cleanup;
    }

    /* 写入 staging.added_*，同名覆盖 */
    aidx = stagingHasAdded(&repo->staging, path);
    if (aidx >= 0) {
        copyStr(repo->staging.added_hashes[aidx], HASH_LEN + 1, blob_hash);
        copyStr(repo->staging.added_files[aidx], MAX_PATH_LEN, path);
    } else {
        if (repo->staging.added_count >= MAX_FILES) {
            fprintf(stderr, "Too many staged files.\n");
            goto add_cleanup;
        }
        copyStr(repo->staging.added_files[repo->staging.added_count], MAX_PATH_LEN, path);
        copyStr(repo->staging.added_hashes[repo->staging.added_count], HASH_LEN + 1, blob_hash);
        repo->staging.added_count++;
    }

    /* 若该文件在 removed_* 里则摘掉 */
    ridx = stagingHasRemoved(&repo->staging, path);
    if (ridx >= 0) {
        stagingRemoveRemoved(&repo->staging, ridx);
    }

    if (saveRepository(repo) != 0) {
        fprintf(stderr, "Failed to save repository.\n");
        goto add_cleanup;
    }
    rc = 0;

add_cleanup:
    free(repo);
    return rc;
}

int gitletRm(const char *filepath)
{
    Repository *repo;
    Commit *head;
    char path[MAX_PATH_LEN];
    int aidx, ridx, hidx, rc = -1;

    if (!filepath || !filepath[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    copyStr(path, sizeof(path), filepath);
    normalizePath(path);

    repo = (Repository *)malloc(sizeof(Repository));
    head = (Commit *)malloc(sizeof(Commit));
    if (!repo || !head) goto rm_cleanup;
    if (loadRepository(repo) != 0) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        goto rm_cleanup;
    }

    aidx = stagingHasAdded(&repo->staging, path);
    if (aidx >= 0) {
        /* 已 staged：撤销该暂存条目，并删除工作区文件 */
        stagingRemoveAdded(&repo->staging, aidx);
        ridx = stagingHasRemoved(&repo->staging, path);
        if (ridx >= 0) stagingRemoveRemoved(&repo->staging, ridx);
        if (deleteFile(path) != 0) {
            fprintf(stderr, "Failed to remove file.\n");
            goto rm_cleanup;
        }
    } else {
        ridx = stagingHasRemoved(&repo->staging, path);
        hidx = (getHeadCommit(head) == 0) ? commitFindFile(head, path) : -1;
        if (hidx < 0 || ridx >= 0) {
            fprintf(stderr, "No reason to remove the file.\n");
            goto rm_cleanup;
        }
        if (repo->staging.removed_count >= MAX_FILES) {
            fprintf(stderr, "Too many removed files.\n");
            goto rm_cleanup;
        }
        copyStr(repo->staging.removed_files[repo->staging.removed_count], MAX_PATH_LEN, path);
        repo->staging.removed_count++;
        if (deleteFile(path) != 0) {
            fprintf(stderr, "Failed to remove file.\n");
            goto rm_cleanup;
        }
    }

    if (saveRepository(repo) != 0) {
        fprintf(stderr, "Failed to save repository.\n");
        goto rm_cleanup;
    }
    rc = 0;

rm_cleanup:
    free(repo);
    free(head);
    return rc;
}

int gitletCommit(const char *message)
{
    Repository *repo;
    Commit *parent;
    Commit *c;
    int bidx, i, idx, rc = -1;

    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    parent = (Commit *)malloc(sizeof(Commit));
    c = (Commit *)malloc(sizeof(Commit));
    if (!repo || !parent || !c) goto commit_cleanup;
    memset(c, 0, sizeof(*c));

    if (loadRepository(repo) != 0) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        goto commit_cleanup;
    }
    if (repo->staging.added_count == 0 && repo->staging.removed_count == 0) {
        fprintf(stderr, "No changes added to the commit.\n");
        goto commit_cleanup;
    }
    if (!message || !message[0]) {
        fprintf(stderr, "Please enter a commit message.\n");
        goto commit_cleanup;
    }

    /* 继承父提交的快照 */
    if (getHeadCommit(parent) == 0) {
        copyStr(c->parent_hash, HASH_LEN + 1, parent->hash);
        for (i = 0; i < parent->file_count && c->file_count < MAX_FILES; ++i) {
            copyStr(c->files[c->file_count], MAX_PATH_LEN, parent->files[i]);
            copyStr(c->file_hashes[c->file_count], HASH_LEN + 1, parent->file_hashes[i]);
            c->file_count++;
        }
    }

    /* 应用 staged add（新增或覆盖） */
    for (i = 0; i < repo->staging.added_count; ++i) {
        idx = commitFindFile(c, repo->staging.added_files[i]);
        if (idx >= 0) {
            copyStr(c->file_hashes[idx], HASH_LEN + 1, repo->staging.added_hashes[i]);
            copyStr(c->files[idx], MAX_PATH_LEN, repo->staging.added_files[i]);
        } else if (c->file_count < MAX_FILES) {
            copyStr(c->files[c->file_count], MAX_PATH_LEN, repo->staging.added_files[i]);
            copyStr(c->file_hashes[c->file_count], HASH_LEN + 1, repo->staging.added_hashes[i]);
            c->file_count++;
        } else {
            fprintf(stderr, "Too many files in commit.\n");
            goto commit_cleanup;
        }
    }

    /* 应用 staged rm（从快照中删除） */
    for (i = 0; i < repo->staging.removed_count; ++i) {
        idx = commitFindFile(c, repo->staging.removed_files[i]);
        if (idx >= 0) snapshotRemoveFile(c, idx);
    }

    copyStr(c->message, MAX_MESSAGE_LEN + 1, message);
    c->timestamp = (long)time(NULL);
    computeCommitHash(c);

    if (saveCommit(c) != 0) {
        fprintf(stderr, "Failed to save commit.\n");
        goto commit_cleanup;
    }

    bidx = findBranch(repo, repo->current_branch);
    if (bidx < 0) {
        if (repo->branch_count >= MAX_BRANCHES) {
            fprintf(stderr, "Too many branches.\n");
            goto commit_cleanup;
        }
        bidx = repo->branch_count++;
        copyStr(repo->branches[bidx].name, MAX_NAME_LEN + 1, repo->current_branch);
    }
    copyStr(repo->branches[bidx].head_hash, HASH_LEN + 1, c->hash);
    repo->staging.added_count = 0;
    repo->staging.removed_count = 0;

    if (saveRepository(repo) != 0) {
        fprintf(stderr, "Failed to save repository.\n");
        goto commit_cleanup;
    }
    rc = 0;

commit_cleanup:
    free(repo);
    free(parent);
    free(c);
    return rc;
}

int gitletLog(void)
{
    Commit *c;
    char next[HASH_LEN + 1];
    int rc = -1;

    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    c = (Commit *)malloc(sizeof(Commit));
    if (!c) return -1;
    if (getHeadCommit(c) != 0) {
        fprintf(stderr, "No commits yet.\n");
        goto log_cleanup;
    }

    for (;;) {
        printCommitLog(c);
        if (!c->parent_hash[0]) break;
        copyStr(next, sizeof(next), c->parent_hash);
        if (loadCommit(next, c) != 0) {
            fprintf(stderr, "Failed to load commit.\n");
            goto log_cleanup;
        }
    }
    rc = 0;

log_cleanup:
    free(c);
    return rc;
}

int gitletGlobalLog(void)
{
    char (*hashes)[HASH_LEN + 1];
    Commit *c;
    int cap = 64, n, i, rc = -1;

    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    c = (Commit *)malloc(sizeof(Commit));
    hashes = allocCommitHashes(cap);
    if (!c || !hashes) goto glog_cleanup;

    for (;;) {
        n = listAllCommits(hashes, cap);
        if (n < 0) {
            fprintf(stderr, "Failed to list commits.\n");
            goto glog_cleanup;
        }
        if (n < cap || cap >= 100000) break;
        {
            int ncap = cap * 2;
            char (*tmp)[HASH_LEN + 1] =
                (char (*)[HASH_LEN + 1])realloc(hashes, (size_t)ncap * (size_t)(HASH_LEN + 1));
            if (!tmp) goto glog_cleanup;
            hashes = tmp;
            cap = ncap;
        }
    }
    if (n == 0) {
        fprintf(stderr, "No commits yet.\n");
        goto glog_cleanup;
    }
    for (i = 0; i < n; ++i) {
        if (loadCommit(hashes[i], c) != 0) {
            fprintf(stderr, "Failed to load commit.\n");
            goto glog_cleanup;
        }
        printCommitLog(c);
    }
    rc = 0;

glog_cleanup:
    free(hashes);
    free(c);
    return rc;
}

int gitletFind(const char *message)
{
    char (*hashes)[HASH_LEN + 1];
    Commit *c;
    int cap = 64, n, i, hits = 0, rc = -1;

    if (!message || !message[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    c = (Commit *)malloc(sizeof(Commit));
    hashes = allocCommitHashes(cap);
    if (!c || !hashes) goto find_cleanup;

    for (;;) {
        n = listAllCommits(hashes, cap);
        if (n < 0) {
            fprintf(stderr, "Failed to list commits.\n");
            goto find_cleanup;
        }
        if (n < cap || cap >= 100000) break;
        {
            int ncap = cap * 2;
            char (*tmp)[HASH_LEN + 1] =
                (char (*)[HASH_LEN + 1])realloc(hashes, (size_t)ncap * (size_t)(HASH_LEN + 1));
            if (!tmp) goto find_cleanup;
            hashes = tmp;
            cap = ncap;
        }
    }
    for (i = 0; i < n; ++i) {
        if (loadCommit(hashes[i], c) != 0) continue;
        if (strcmp(c->message, message) == 0) {
            fprintf(stdout, "Found %s\n", c->hash);
            hits++;
        }
    }
    if (hits == 0) {
        fprintf(stderr, "Found no commit with that message.\n");
        goto find_cleanup;
    }
    rc = 0;

find_cleanup:
    free(hashes);
    free(c);
    return rc;
}

int gitletStatus(void)
{
    Repository *repo;
    char *branches[MAX_BRANCHES];
    char *added[MAX_FILES];
    char *removed[MAX_FILES];
    int i, rc = -1;

    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        goto status_cleanup;
    }

    fprintf(stdout, "=== Branches ===\n");
    for (i = 0; i < repo->branch_count; ++i) branches[i] = repo->branches[i].name;
    qsort(branches, (size_t)repo->branch_count, sizeof(char *), cmpStrPtr);
    for (i = 0; i < repo->branch_count; ++i) {
        if (strcmp(branches[i], repo->current_branch) == 0) fprintf(stdout, "*");
        fprintf(stdout, "%s\n", branches[i]);
    }
    fprintf(stdout, "\n");

    fprintf(stdout, "=== Staged Files ===\n");
    for (i = 0; i < repo->staging.added_count; ++i) added[i] = repo->staging.added_files[i];
    qsort(added, (size_t)repo->staging.added_count, sizeof(char *), cmpStrPtr);
    for (i = 0; i < repo->staging.added_count; ++i) fprintf(stdout, "%s\n", added[i]);
    fprintf(stdout, "\n");

    fprintf(stdout, "=== Removed Files ===\n");
    for (i = 0; i < repo->staging.removed_count; ++i) removed[i] = repo->staging.removed_files[i];
    qsort(removed, (size_t)repo->staging.removed_count, sizeof(char *), cmpStrPtr);
    for (i = 0; i < repo->staging.removed_count; ++i) fprintf(stdout, "%s\n", removed[i]);
    fprintf(stdout, "\n");

    rc = 0;

status_cleanup:
    free(repo);
    return rc;
}

/* ==================== 7. 命令层：组员 C ==================== */

static int resolveCommitId(const char *in, char *out)
{
    char dir[MAX_PATH_LEN * 2];
    char found[HASH_LEN + 1];
    DIR *d;
    struct dirent *e;
    int hits = 0;
    size_t len;

    if (!in || !in[0]) return -1;
    if (strlen(in) == HASH_LEN && commitExists(in)) {
        copyStr(out, HASH_LEN + 1, in);
        return 0;
    }
    len = strlen(in);
    if (len > HASH_LEN) return -1;

    gitletPath(dir, sizeof(dir), "commits");
    d = opendir(dir);
    if (!d) return -1;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (strlen(e->d_name) != HASH_LEN) continue;
        if (strncmp(e->d_name, in, len) != 0) continue;
        hits++;
        if (hits == 1) copyStr(found, sizeof(found), e->d_name);
    }
    closedir(d);
    if (hits != 1) return -1; /* 找不到或不唯一都算失败 */
    copyStr(out, HASH_LEN + 1, found);
    return 0;
}

/* 把某个提交的快照整体写回工作区（调用前应先 clearWorkingDirectory） */
static int writeSnapshot(const Commit *c)
{
    int i;
    for (i = 0; i < c->file_count; ++i) {
        if (restoreBlobToFile(c->file_hashes[i], c->files[i]) != 0) return -1;
    }
    return 0;
}

/* 工作区里是否存在"不在 HEAD 快照里"的文件（会被 checkout 覆盖，属于危险操作） */
static bool hasUntrackedFiles(void)
{
    static char files[MAX_FILES][MAX_PATH_LEN];
    Commit *head;
    int n, i;
    bool danger = false;

    n = getWorkingFiles(files, MAX_FILES);
    if (n <= 0) return false;
    head = (Commit *)malloc(sizeof(Commit));
    if (!head) return true;
    if (getHeadCommit(head) != 0) {
        free(head);
        return n > 0;
    }
    for (i = 0; i < n; ++i) {
        if (commitFindFile(head, files[i]) < 0) {
            danger = true;
            break;
        }
    }
    free(head);
    return danger;
}

static void snapshotOverwrite(Commit *dst, int idx, const Commit *src, int sidx)
{
    copyStr(dst->files[idx], MAX_PATH_LEN, src->files[sidx]);
    copyStr(dst->file_hashes[idx], HASH_LEN + 1, src->file_hashes[sidx]);
}

static int snapshotAppend(Commit *dst, const char *path, const char *hash)
{
    if (dst->file_count >= MAX_FILES) return -1;
    copyStr(dst->files[dst->file_count], MAX_PATH_LEN, path);
    copyStr(dst->file_hashes[dst->file_count], HASH_LEN + 1, hash);
    dst->file_count++;
    return 0;
}

static void snapshotRemove(Commit *dst, int idx)
{
    int i;
    for (i = idx; i < dst->file_count - 1; ++i) {
        copyStr(dst->files[i], MAX_PATH_LEN, dst->files[i + 1]);
        copyStr(dst->file_hashes[i], HASH_LEN + 1, dst->file_hashes[i + 1]);
    }
    dst->file_count--;
}

/* 三方合并快照：以 base 为共同祖先，以当前分支为底，叠加给定分支的增/改/删
 * 冲突（两边都改了同一个文件）按老师文档的简化策略取给定分支版本 */
static void mergeSnapshots(const Commit *base, const Commit *cur, const Commit *giv, Commit *out)
{
    int i, j, g, k;

    out->file_count = 0;
    for (i = 0; i < cur->file_count; ++i) {
        snapshotAppend(out, cur->files[i], cur->file_hashes[i]);
    }

    /* 1. 给定分支相对 base 的新增 / 修改 */
    for (i = 0; i < giv->file_count; ++i) {
        j = commitFindFile(base, giv->files[i]);
        if (j >= 0 && strcmp(giv->file_hashes[i], base->file_hashes[j]) == 0) continue; /* 没改 */
        g = commitFindFile(cur, giv->files[i]);
        if (g >= 0) {
            snapshotOverwrite(out, g, giv, i); /* 冲突或当前未改，都取给定版本 */
        } else {
            snapshotAppend(out, giv->files[i], giv->file_hashes[i]);
        }
    }

    /* 2. 给定分支相对 base 的删除（当前分支改过该文件就保留当前版本） */
    for (i = 0; i < base->file_count; ++i) {
        if (commitFindFile(giv, base->files[i]) >= 0) continue;
        g = commitFindFile(cur, base->files[i]);
        if (g >= 0 && strcmp(cur->file_hashes[g], base->file_hashes[i]) != 0) continue;
        k = commitFindFile(out, base->files[i]);
        if (k >= 0) snapshotRemove(out, k);
    }

    /* 3. 当前分支相对 base 的删除，且给定分支没动过 -> 也删掉 */
    for (i = 0; i < base->file_count; ++i) {
        if (commitFindFile(cur, base->files[i]) >= 0) continue;
        j = commitFindFile(giv, base->files[i]);
        if (j >= 0 && strcmp(giv->file_hashes[j], base->file_hashes[i]) != 0) continue;
        k = commitFindFile(out, base->files[i]);
        if (k >= 0) snapshotRemove(out, k);
    }
}

int gitletBranch(const char *branch_name)
{
    Repository *repo;
    Commit *head;
    int rc = -1;

    if (!branch_name || !branch_name[0] || strlen(branch_name) > MAX_NAME_LEN) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    head = (Commit *)malloc(sizeof(Commit));
    if (!repo || !head) goto gitletBranch_cleanup;

    if (loadRepository(repo) != 0) goto gitletBranch_cleanup;
    if (findBranch(repo, branch_name) >= 0) {
        fprintf(stderr, "A branch with that name already exists.\n");
    } else if (getHeadCommit(head) != 0) {
        fprintf(stderr, "No commits yet.\n");
    } else if (repo->branch_count >= MAX_BRANCHES) {
        fprintf(stderr, "Too many branches.\n");
    } else {
        copyStr(repo->branches[repo->branch_count].name, MAX_NAME_LEN + 1, branch_name);
        copyStr(repo->branches[repo->branch_count].head_hash, HASH_LEN + 1, head->hash);
        repo->branch_count++;
        if (saveRepository(repo) == 0) rc = 0;
    }

gitletBranch_cleanup:
    free(repo);
    free(head);
    return rc;
}

int gitletRmBranch(const char *branch_name)
{
    Repository *repo;
    int idx, i, rc = -1;

    if (!branch_name || !branch_name[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) goto rm_branch_cleanup;

    idx = findBranch(repo, branch_name);
    if (idx < 0) {
        fprintf(stderr, "A branch with that name does not exist.\n");
    } else if (strcmp(branch_name, repo->current_branch) == 0) {
        fprintf(stderr, "Cannot remove the current branch.\n");
    } else {
        for (i = idx; i < repo->branch_count - 1; ++i) {
            repo->branches[i] = repo->branches[i + 1];
        }
        repo->branch_count--;
        if (saveRepository(repo) == 0) rc = 0;
    }

rm_branch_cleanup:
    free(repo);
    return rc;
}

int gitletCheckoutBranch(const char *branch_name)
{
    Repository *repo;
    Commit *target;
    int idx, rc = -1;

    if (!branch_name || !branch_name[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    target = (Commit *)malloc(sizeof(Commit));
    if (!repo || !target) goto checkout_branch_cleanup;

    if (loadRepository(repo) != 0) goto checkout_branch_cleanup;
    idx = findBranch(repo, branch_name);
    if (idx < 0) {
        fprintf(stderr, "No such branch: %s.\n", branch_name);
    } else if (strcmp(branch_name, repo->current_branch) == 0) {
        fprintf(stderr, "No need to checkout the current branch.\n");
    } else if (loadCommit(repo->branches[idx].head_hash, target) != 0) {
        fprintf(stderr, "Failed to load branch commit.\n");
    } else if (repo->staging.added_count > 0 || repo->staging.removed_count > 0) {
        fprintf(stderr, "There is an untracked file in the way; delete it, or add and commit it first.\n");
    } else if (hasUntrackedFiles()) {
        fprintf(stderr, "There is an untracked file in the way; delete it, or add and commit it first.\n");
    } else if (clearWorkingDirectory() != 0) {
        fprintf(stderr, "Failed to clean working directory.\n");
    } else if (writeSnapshot(target) != 0) {
        fprintf(stderr, "Failed to restore working directory.\n");
    } else {
        repo->staging.added_count = 0;
        repo->staging.removed_count = 0;
        copyStr(repo->current_branch, MAX_NAME_LEN + 1, branch_name);
        if (saveRepository(repo) == 0) rc = 0;
    }

checkout_branch_cleanup:
    free(repo);
    free(target);
    return rc;
}

int gitletCheckoutFile(const char *commit_id, const char *filepath)
{
    Commit *c;
    char full[HASH_LEN + 1];
    int idx, rc = -1;

    if (!commit_id || !filepath) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    c = (Commit *)malloc(sizeof(Commit));
    if (!c) return -1;

    if (resolveCommitId(commit_id, full) != 0) {
        fprintf(stderr, "No commit with that id exists.\n");
    } else if (loadCommit(full, c) != 0) {
        fprintf(stderr, "No commit with that id exists.\n");
    } else {
        idx = commitFindFile(c, filepath);
        if (idx < 0) {
            fprintf(stderr, "File does not exist in that commit.\n");
        } else if (restoreBlobToFile(c->file_hashes[idx], filepath) == 0) {
            rc = 0;
        } else {
            fprintf(stderr, "Failed to restore file.\n");
        }
    }
    free(c);
    return rc;
}

int gitletCheckoutHeadFile(const char *filepath)
{
    Commit *head;
    int idx, rc = -1;

    if (!filepath) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    head = (Commit *)malloc(sizeof(Commit));
    if (!head) return -1;

    if (getHeadCommit(head) != 0) {
        fprintf(stderr, "No commits yet.\n");
    } else {
        idx = commitFindFile(head, filepath);
        if (idx < 0) {
            fprintf(stderr, "File does not exist in that commit.\n");
        } else if (restoreBlobToFile(head->file_hashes[idx], filepath) == 0) {
            rc = 0;
        } else {
            fprintf(stderr, "Failed to restore file.\n");
        }
    }
    free(head);
    return rc;
}

int gitletReset(const char *commit_id)
{
    static char files[MAX_FILES][MAX_PATH_LEN];
    Repository *repo;
    Commit *target;
    Commit *cur;
    char full[HASH_LEN + 1];
    bool hasHead;
    int n, i, idx, rc = -1;

    if (!commit_id) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    target = (Commit *)malloc(sizeof(Commit));
    cur = (Commit *)malloc(sizeof(Commit));
    if (!repo || !target || !cur) goto reset_cleanup;

    if (resolveCommitId(commit_id, full) != 0) {
        fprintf(stderr, "No commit with that id exists.\n");
        goto reset_cleanup;
    }
    if (loadCommit(full, target) != 0) {
        fprintf(stderr, "No commit with that id exists.\n");
        goto reset_cleanup;
    }

    /* 未跟踪文件（既不在 HEAD 也不在目标快照里）保留；其余 tracked 文件删掉后按目标快照重写 */
    n = getWorkingFiles(files, MAX_FILES);
    hasHead = getHeadCommit(cur) == 0;
    for (i = 0; i < n; ++i) {
        if (commitFindFile(target, files[i]) >= 0 ||
            (hasHead && commitFindFile(cur, files[i]) >= 0)) {
            deleteFile(files[i]);
        }
    }
    if (writeSnapshot(target) != 0) {
        fprintf(stderr, "Failed to restore working directory.\n");
        goto reset_cleanup;
    }

    if (loadRepository(repo) != 0) { fprintf(stderr, "Failed to load repository.\n"); goto reset_cleanup; }
    idx = findBranch(repo, repo->current_branch);
    if (idx < 0) {
        /* 空仓库（还没有任何提交）时 branches.txt 里可能没有当前分支条目，补一条 */
        if (repo->branch_count >= MAX_BRANCHES) {
            fprintf(stderr, "Current branch is missing.\n");
            goto reset_cleanup;
        }
        idx = repo->branch_count++;
        copyStr(repo->branches[idx].name, MAX_NAME_LEN + 1, repo->current_branch);
    }
    copyStr(repo->branches[idx].head_hash, HASH_LEN + 1, full);
    repo->staging.added_count = 0;
    repo->staging.removed_count = 0;
    if (saveRepository(repo) == 0) rc = 0;
    else fprintf(stderr, "Failed to save repository.\n");

reset_cleanup:
    free(repo);
    free(target);
    free(cur);
    return rc;
}

/*
 * merge 前置检查：这三种情况一律拦——
 *   ① 暂存区非空；② HEAD 里的 tracked 文件被改或被删；
 *   ③ 未跟踪文件会被合并结果覆盖（与规格一致；只是摆在工作区的无关文件不拦）。
 */
static bool mergeBlocked(const Repository *repo, const Commit *head, const Commit *giv)
{
    static char files[MAX_FILES][MAX_PATH_LEN];
    int n, i, j;

    if (repo->staging.added_count > 0 || repo->staging.removed_count > 0) return true;
    n = getWorkingFiles(files, MAX_FILES);
    if (n < 0) return true;

    if (head) {
        for (i = 0; i < head->file_count; ++i) {
            char h[HASH_LEN + 1];
            int found = -1;
            for (j = 0; j < n; ++j) {
                if (sameName(files[j], head->files[i])) {
                    found = j;
                    break;
                }
            }
            if (found < 0) return true;                    /* 被删 */
            if (hashFile(files[found], h) != 0) return true;
            if (strcmp(h, head->file_hashes[i]) != 0) return true; /* 被改 */
        }
    }
    for (j = 0; j < n; ++j) {
        if (head && commitFindFile(head, files[j]) >= 0) continue;
        if (commitFindFile(giv, files[j]) >= 0) return true;   /* 会被覆盖 */
    }
    return false;
}

/* 把工作区切到快照 c：只删 cur 或 c 里跟踪的文件，工作区里的无关文件保留 */
static int switchWorktree(const Commit *cur, const Commit *c)
{
    static char files[MAX_FILES][MAX_PATH_LEN];
    int n, i;

    n = getWorkingFiles(files, MAX_FILES);
    if (n < 0) return -1;
    for (i = 0; i < n; ++i) {
        if (commitFindFile(c, files[i]) >= 0 || (cur && commitFindFile(cur, files[i]) >= 0)) {
            deleteFile(files[i]);
        }
    }
    return writeSnapshot(c);
}

int gitletMerge(const char *branch_name)
{
    Repository *repo;
    Commit *cur, *giv, *base, *result;
    char msg[MAX_MESSAGE_LEN + 1];
    int idx, fidx, rc = -1;

    if (!branch_name || !branch_name[0]) {
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }
    repo = (Repository *)malloc(sizeof(Repository));
    cur = (Commit *)malloc(sizeof(Commit));
    giv = (Commit *)malloc(sizeof(Commit));
    base = (Commit *)malloc(sizeof(Commit));
    result = (Commit *)malloc(sizeof(Commit));
    if (!repo || !cur || !giv || !base || !result) goto merge_cleanup;

    if (loadRepository(repo) != 0) goto merge_cleanup;

    idx = findBranch(repo, branch_name);
    if (idx < 0) {
        fprintf(stderr, "A branch with that name does not exist.\n");
        goto merge_cleanup;
    }
    if (strcmp(branch_name, repo->current_branch) == 0) {
        fprintf(stderr, "Cannot merge a branch with itself.\n");
        goto merge_cleanup;
    }
    if (getHeadCommit(cur) != 0) {
        fprintf(stderr, "No commits yet.\n");
        goto merge_cleanup;
    }
    if (loadCommit(repo->branches[idx].head_hash, giv) != 0) {
        fprintf(stderr, "Failed to load branch commit.\n");
        goto merge_cleanup;
    }
    if (mergeBlocked(repo, cur, giv)) {
        fprintf(stderr, "There is an untracked file in the way; delete it, or add and commit it first.\n");
        goto merge_cleanup;
    }

    /* 情况 1：目标已经是当前分支的祖先，什么都不用做 */
    if (isAncestor(giv->hash, cur->hash)) {
        fprintf(stdout, "Given branch is an ancestor of the current branch.\n");
        rc = 0;
        goto merge_cleanup;
    }

    /* 情况 2：当前分支是目标的祖先 —— 快进 */
    if (isAncestor(cur->hash, giv->hash)) {
        if (switchWorktree(cur, giv) != 0) {
            fprintf(stderr, "Failed to restore working directory.\n");
            goto merge_cleanup;
        }
        fidx = findBranch(repo, repo->current_branch);
        copyStr(repo->branches[fidx].head_hash, HASH_LEN + 1, giv->hash);
        repo->staging.added_count = 0;
        repo->staging.removed_count = 0;
        if (saveRepository(repo) == 0) {
            fprintf(stdout, "Current branch fast-forwarded.\n");
            rc = 0;
        }
        goto merge_cleanup;
    }

    /* 情况 3：真合并 —— 三方合并 + 双父提交 */
    memset(base, 0, sizeof(*base));
    if (findCommonAncestor(cur->hash, giv->hash, base->hash) != 0 ||
        loadCommit(base->hash, base) != 0) {
        fprintf(stderr, "Failed to find the split point.\n");
        goto merge_cleanup;
    }

    memset(result, 0, sizeof(*result));
    mergeSnapshots(base, cur, giv, result);
    snprintf(msg, sizeof(msg), "Merged %s into %s.", branch_name, repo->current_branch);
    copyStr(result->message, MAX_MESSAGE_LEN + 1, msg);
    copyStr(result->parent_hash, HASH_LEN + 1, cur->hash);
    copyStr(result->merge_parent_hash, HASH_LEN + 1, giv->hash);
    result->timestamp = (long)time(NULL);
    computeCommitHash(result);

    if (saveCommit(result) != 0) {
        fprintf(stderr, "Failed to save merge commit.\n");
        goto merge_cleanup;
    }
    if (switchWorktree(cur, result) != 0) {
        fprintf(stderr, "Failed to restore working directory.\n");
        goto merge_cleanup;
    }
    fidx = findBranch(repo, repo->current_branch);
    copyStr(repo->branches[fidx].head_hash, HASH_LEN + 1, result->hash);
    repo->staging.added_count = 0;
    repo->staging.removed_count = 0;
    if (saveRepository(repo) == 0) rc = 0;

merge_cleanup:
    free(repo);
    free(cur);
    free(giv);
    free(base);
    free(result);
    return rc;
}

/* ==================== 8. 远程命令（加分项，组长实现） ==================== */

/*
 * 远程模型：remotes.txt 里登记「远程名 → 对方 .gitlet 目录路径」。
 * push/fetch 只是按哈希把 commits/<hash> 与 blobs/<hash> 拷进/拷出，
 * 再改对方的 branches.txt —— 没有网络，纯文件复制，正好演示图遍历 + 序列化复用。
 */

/* 8.1 读某个 .gitlet 目录下的 branches.txt（不依赖当前工作目录） */
static int readDirBranches(const char *dir,
                           char names[][MAX_NAME_LEN + 1],
                           char hashes[][HASH_LEN + 1],
                           int max, int *count,
                           char *current, size_t current_size)
{
    char path[MAX_PATH_LEN * 2];
    char line[MAX_LINE_LEN];
    char name[MAX_NAME_LEN + 1];
    char hash[HASH_LEN + 1];
    FILE *fp;

    *count = 0;
    if (current && current_size > 0) current[0] = '\0';
    joinPath(path, sizeof(path), dir, "branches.txt");
    fp = fopen(path, "r");
    if (!fp) return -1;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "current ", 8) == 0) {
            if (current && current_size > 0) {
                sscanf(line + 8, "%128s", name);
                copyStr(current, current_size, name);
            }
        } else if (sscanf(line, "%128s %8s", name, hash) == 2 && *count < max) {
            copyStr(names[*count], MAX_NAME_LEN + 1, name);
            copyStr(hashes[*count], HASH_LEN + 1, hash);
            (*count)++;
        }
    }
    fclose(fp);
    return 0;
}

/* 8.2 在对方 .gitlet 的 branches.txt 里新增/更新一个分支指针 */
static int writeDirBranch(const char *dir, const char *name, const char *hash)
{
    static char names[MAX_BRANCHES][MAX_NAME_LEN + 1];
    static char hashes[MAX_BRANCHES][HASH_LEN + 1];
    char path[MAX_PATH_LEN * 2];
    char current[MAX_NAME_LEN + 1];
    int count = 0, i, found = 0;
    FILE *fp;

    readDirBranches(dir, names, hashes, MAX_BRANCHES, &count, current, sizeof(current));
    for (i = 0; i < count; ++i) {
        if (strcmp(names[i], name) == 0) {
            copyStr(hashes[i], HASH_LEN + 1, hash);
            found = 1;
            break;
        }
    }
    if (!found) {
        if (count >= MAX_BRANCHES) return -1;
        copyStr(names[count], MAX_NAME_LEN + 1, name);
        copyStr(hashes[count], HASH_LEN + 1, hash);
        count++;
    }
    joinPath(path, sizeof(path), dir, "branches.txt");
    fp = fopen(path, "w");
    if (!fp) return -1;
    if (current[0]) fprintf(fp, "current %s\n", current);
    for (i = 0; i < count; ++i) fprintf(fp, "%s %s\n", names[i], hashes[i]);
    fclose(fp);
    return 0;
}

/* 8.3 取对方某个分支的提交哈希；返回 0 表示存在 */
static int dirBranchHead(const char *dir, const char *branch, char *hash)
{
    static char names[MAX_BRANCHES][MAX_NAME_LEN + 1];
    static char hashes[MAX_BRANCHES][HASH_LEN + 1];
    int count = 0, i;

    if (readDirBranches(dir, names, hashes, MAX_BRANCHES, &count, NULL, 0) != 0) return -1;
    for (i = 0; i < count; ++i) {
        if (strcmp(names[i], branch) == 0) {
            copyStr(hash, HASH_LEN + 1, hashes[i]);
            return 0;
        }
    }
    return -1;
}

/* 8.4 单文件拷贝（同一哈希的目标已存在就跳过） */
static int copyOneObject(const char *src_dir, const char *dst_dir,
                         const char *hash, const char *sub)
{
    char src[MAX_PATH_LEN * 2];
    char dst[MAX_PATH_LEN * 2];
    char dst_sub[MAX_PATH_LEN * 2];

    joinPath(src, sizeof(src), src_dir, sub);
    joinPath(src, sizeof(src), src, hash);
    if (!fileExists(src)) return -1;
    joinPath(dst_sub, sizeof(dst_sub), dst_dir, sub);
    if (createDirectory(dst_sub) != 0) return -1;
    joinPath(dst, sizeof(dst), dst_sub, hash);
    if (fileExists(dst)) return 0;
    return copyFile(src, dst);
}

/* 8.5 拷贝一个提交引用的全部 blob */
static int copyBlobsOfCommit(const char *src_dir, const char *dst_dir,
                             const char *commit_hash)
{
    char path[MAX_PATH_LEN * 2];
    char line[MAX_LINE_LEN];
    char bhash[HASH_LEN + 1];
    FILE *fp;
    int rc = 0;

    joinPath(path, sizeof(path), src_dir, "commits");
    joinPath(path, sizeof(path), path, commit_hash);
    fp = fopen(path, "r");
    if (!fp) return -1;
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "file:", 5) == 0 && sscanf(line + 5, "%8s", bhash) == 1) {
            if (copyOneObject(src_dir, dst_dir, bhash, "blobs") != 0) rc = -1;
        }
    }
    fclose(fp);
    return rc;
}

/*
 * 8.6 从 src_dir 起，把 commit_hash 及其全部祖先（含合并父）连同 blob
 *     拷到 dst_dir —— 用 HashSet 当 BFS 队列，天然去重。
 */
static int copyCommitsBetween(const char *src_dir, const char *commit_hash,
                              const char *dst_dir)
{
    HashSet q;
    int i, rc = 0;

    if (!commit_hash || !commit_hash[0]) return -1;
    if (setInit(&q, 64) != 0) return -1;
    if (setAdd(&q, commit_hash) != 0) {
        setFree(&q);
        return -1;
    }

    for (i = 0; i < q.count; ++i) {
        char hash[HASH_LEN + 1];
        char src[MAX_PATH_LEN * 2];
        char dst[MAX_PATH_LEN * 2];
        char parent[2][HASH_LEN + 1] = { "", "" };
        int pn = 0;
        char line[MAX_LINE_LEN];
        FILE *fp;

        copyStr(hash, sizeof(hash), q.items[i]);
        joinPath(src, sizeof(src), src_dir, "commits");
        joinPath(src, sizeof(src), src, hash);
        fp = fopen(src, "r");
        if (!fp) {
            rc = -1;
            break;
        }
        while (fgets(line, sizeof(line), fp)) {
            if (pn < 2 &&
                (strncmp(line, "parent:", 7) == 0 || strncmp(line, "merge:", 6) == 0)) {
                const char *v = (line[0] == 'p') ? line + 7 : line + 6;
                if (v[0] != '-' && sscanf(v, "%8s", parent[pn]) == 1) pn++;
            }
        }
        fclose(fp);

        joinPath(dst, sizeof(dst), dst_dir, "commits");
        if (createDirectory(dst) != 0) {
            rc = -1;
            break;
        }
        joinPath(dst, sizeof(dst), dst, hash);
        if (!fileExists(dst)) {
            joinPath(src, sizeof(src), src_dir, "commits");
            joinPath(src, sizeof(src), src, hash);
            if (copyFile(src, dst) != 0 || copyBlobsOfCommit(src_dir, dst_dir, hash) != 0) {
                rc = -1;
                break;
            }
        }
        if (parent[0][0] && setAdd(&q, parent[0]) != 0) {
            rc = -1;
            break;
        }
        if (parent[1][0] && setAdd(&q, parent[1]) != 0) {
            rc = -1;
            break;
        }
    }

    setFree(&q);
    return rc;
}

int getRemotePath(const char *remote_name, char *remote_path)
{
    Repository *repo;
    int i, rc = -1;

    if (!remote_name || !remote_path) return -1;
    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) == 0) {
        for (i = 0; i < repo->remote_count; ++i) {
            if (strcmp(repo->remotes[i].name, remote_name) == 0) {
                copyStr(remote_path, MAX_PATH_LEN, repo->remotes[i].path);
                rc = 0;
                break;
            }
        }
    }
    free(repo);
    return rc;
}

int copyCommitAndAncestors(const char *commit_hash, const char *target_gitlet_dir)
{
    if (!commit_hash || !target_gitlet_dir) return -1;
    return copyCommitsBetween(GITLET_DIR, commit_hash, target_gitlet_dir);
}

int copyBlob(const char *blob_hash, const char *target_gitlet_dir)
{
    if (!blob_hash || !target_gitlet_dir) return -1;
    return copyOneObject(GITLET_DIR, target_gitlet_dir, blob_hash, "blobs");
}

int gitletAddRemote(const char *remote_name, const char *remote_path)
{
    Repository *repo;
    char path[MAX_PATH_LEN];
    char probe[MAX_PATH_LEN * 2];
    int i, rc = -1;

    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        fprintf(stdout, "Not in an initialized Gitlet directory.\n");
        free(repo);
        return -1;
    }
    for (i = 0; i < repo->remote_count; ++i) {
        if (strcmp(repo->remotes[i].name, remote_name) == 0) {
            fprintf(stdout, "A remote with that name already exists.\n");
            free(repo);
            return -1;
        }
    }
    copyStr(path, sizeof(path), remote_path ? remote_path : "");
    normalizePath(path);
    joinPath(probe, sizeof(probe), path, "branches.txt");
    if (!fileExists(probe)) {
        fprintf(stdout, "Remote directory does not exist.\n");
        free(repo);
        return -1;
    }
    if (repo->remote_count >= MAX_REMOTES) {
        fprintf(stdout, "Too many remotes.\n");
        free(repo);
        return -1;
    }
    copyStr(repo->remotes[repo->remote_count].name, MAX_NAME_LEN + 1, remote_name);
    copyStr(repo->remotes[repo->remote_count].path, MAX_PATH_LEN, path);
    repo->remote_count++;
    if (saveRepository(repo) == 0) rc = 0;
    free(repo);
    return rc;
}

int gitletRmRemote(const char *remote_name)
{
    Repository *repo;
    int i, j, rc = -1;

    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        fprintf(stdout, "Not in an initialized Gitlet directory.\n");
        free(repo);
        return -1;
    }
    for (i = 0; i < repo->remote_count; ++i) {
        if (strcmp(repo->remotes[i].name, remote_name) == 0) {
            for (j = i; j < repo->remote_count - 1; ++j) {
                repo->remotes[j] = repo->remotes[j + 1];
            }
            repo->remote_count--;
            if (saveRepository(repo) == 0) rc = 0;
            break;
        }
    }
    if (rc != 0) fprintf(stdout, "No remote with that name.\n");
    free(repo);
    return rc;
}

int gitletPush(const char *remote_name, const char *remote_branch_name)
{
    Repository *repo;
    Commit *head;
    char remote[MAX_PATH_LEN];
    char head_hash[HASH_LEN + 1];
    char remote_head[HASH_LEN + 1];
    int rc = -1;

    repo = (Repository *)malloc(sizeof(Repository));
    head = (Commit *)malloc(sizeof(Commit));
    if (!repo || !head) {
        free(repo);
        free(head);
        return -1;
    }
    if (loadRepository(repo) != 0) {
        fprintf(stdout, "Not in an initialized Gitlet directory.\n");
        goto push_done;
    }
    if (getRemotePath(remote_name, remote) != 0) {
        fprintf(stdout, "No remote with that name.\n");
        goto push_done;
    }
    if (repo->staging.added_count > 0 || repo->staging.removed_count > 0) {
        fprintf(stdout, "Please commit your changes before pushing.\n");
        goto push_done;
    }
    if (getHeadCommit(head) != 0) {
        fprintf(stdout, "No commits yet.\n");
        goto push_done;
    }
    copyStr(head_hash, sizeof(head_hash), head->hash);

    if (dirBranchHead(remote, remote_branch_name, remote_head) == 0 &&
        !isAncestor(remote_head, head_hash)) {
        fprintf(stdout, "Remote branch has commits that are not in the current branch.\n");
        goto push_done;
    }
    if (copyCommitsBetween(GITLET_DIR, head_hash, remote) != 0) {
        fprintf(stdout, "Failed to copy commits to the remote.\n");
        goto push_done;
    }
    if (writeDirBranch(remote, remote_branch_name, head_hash) != 0) {
        fprintf(stdout, "Failed to update the remote branch.\n");
        goto push_done;
    }
    rc = 0;

push_done:
    free(repo);
    free(head);
    return rc;
}

int gitletFetch(const char *remote_name, const char *remote_branch_name)
{
    Repository *repo;
    char remote[MAX_PATH_LEN];
    char remote_head[HASH_LEN + 1];
    char local_branch[MAX_NAME_LEN + 1];
    int i, rc = -1;

    repo = (Repository *)malloc(sizeof(Repository));
    if (!repo) return -1;
    if (loadRepository(repo) != 0) {
        fprintf(stdout, "Not in an initialized Gitlet directory.\n");
        free(repo);
        return -1;
    }
    if (getRemotePath(remote_name, remote) != 0) {
        fprintf(stdout, "No remote with that name.\n");
        free(repo);
        return -1;
    }
    if (dirBranchHead(remote, remote_branch_name, remote_head) != 0) {
        fprintf(stdout, "That remote does not have that branch.\n");
        free(repo);
        return -1;
    }
    if ((int)strlen(remote_name) + 1 + (int)strlen(remote_branch_name) > MAX_NAME_LEN) {
        fprintf(stdout, "Remote branch name is too long.\n");
        free(repo);
        return -1;
    }
    snprintf(local_branch, sizeof(local_branch), "%s/%s", remote_name, remote_branch_name);

    if (copyCommitsBetween(remote, remote_head, GITLET_DIR) != 0) {
        fprintf(stdout, "Failed to copy commits from the remote.\n");
        free(repo);
        return -1;
    }
    i = findBranch(repo, local_branch);
    if (i >= 0) {
        copyStr(repo->branches[i].head_hash, HASH_LEN + 1, remote_head);
    } else {
        if (repo->branch_count >= MAX_BRANCHES) {
            fprintf(stdout, "Too many branches.\n");
            free(repo);
            return -1;
        }
        copyStr(repo->branches[repo->branch_count].name, MAX_NAME_LEN + 1, local_branch);
        copyStr(repo->branches[repo->branch_count].head_hash, HASH_LEN + 1, remote_head);
        repo->branch_count++;
    }
    if (saveRepository(repo) == 0) rc = 0;
    free(repo);
    return rc;
}

int gitletPull(const char *remote_name, const char *remote_branch_name)
{
    char local_branch[MAX_NAME_LEN + 1];

    if (gitletFetch(remote_name, remote_branch_name) != 0) return -1;
    snprintf(local_branch, sizeof(local_branch), "%s/%s", remote_name, remote_branch_name);
    return gitletMerge(local_branch);
}





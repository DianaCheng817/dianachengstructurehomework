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
 *   7. 命令层 branch..merge  —— 组员 C（只留 TODO 骨架）
 *   8. 远程命令（加分项）     —— 待定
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
    if (!name || !name[0]) {
        copyStr(out, out_size, dir);
        return;
    }
    snprintf(out, out_size, "%s%c%s", dir, SEP, name);
    normalizePath(out);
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
            commit->file_count = (int)strtol(line + 6, NULL, 10);
            if (commit->file_count > MAX_FILES) commit->file_count = MAX_FILES;
        } else if (strncmp(line, "file:", 5) == 0) {
            char *p = line + 5;
            char *nl;
            if (commit->file_count < 0) commit->file_count = 0;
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
 * 以下是留给组员 B 的函数骨架。写代码时请保留函数名与签名，
 * 只替换 return 语句，并在实现前先读完 README 的“命令行为与文案”一节。
 * 统一要求：成功返回 0；任何失败都 fprintf(stderr, ...) 后返回 -1。
 */

static int todoB(const char *cmd)
{
    fprintf(stderr, "[TODO] gitlet %s is assigned to member B (not implemented yet).\n", cmd);
    return -1;
}

int gitletAdd(const char *filepath)
{
    (void)filepath;
    /* TODO(B)：文件不存在 -> "File does not exist."
     * 否则 saveBlobFromFile() 拿哈希，写入 staging.added_*（同名覆盖），
     * 若该文件在 removed_* 里则从 removed 中删掉。 */
    return todoB("add");
}

int gitletRm(const char *filepath)
{
    (void)filepath;
    /* TODO(B)：在 added_* 里 -> 直接删掉该条目；
     * 在 HEAD 快照里且未 staged -> 记入 removed_*；
     * 两者都不是 -> "No reason to remove the file." */
    return todoB("rm");
}

int gitletCommit(const char *message)
{
    (void)message;
    /* TODO(B)：空暂存区 -> "No changes added to the commit."
     * 空消息 -> "Please enter a commit message."
     * 流程：继承 HEAD 的文件表 -> 应用 added（覆盖）/ removed（删除）
     *       -> 计算 hash -> saveCommit -> 更新 branches/<当前分支> -> 清空暂存区 */
    return todoB("commit");
}

int gitletLog(void)
{
    /* TODO(B)：从 HEAD 沿 parent_hash 一直到根，格式：
     * ===
     * commit <hash>
     * Date: <本地时间>
     * <message>
     * （合并提交在两父行之后加 "Merge: <父1> <父2>"），每条之间空一行 */
    return todoB("log");
}

int gitletGlobalLog(void)
{
    /* TODO(B)：用 listAllCommits() 拿到全部提交，按时间从新到旧逐条输出。 */
    return todoB("global-log");
}

int gitletFind(const char *message)
{
    (void)message;
    /* TODO(B)：遍历全部提交，命中输出 "Found" 行；一条都没有 -> "Found no commit with that message." */
    return todoB("find");
}

int gitletStatus(void)
{
    /* TODO(B)：三段输出，各自按字典序排序：
     * === Branches ===     当前分支名前加 '*'
     * === Staged Files ===
     * === Removed Files === */
    return todoB("status");
}

/* ==================== 7. 命令层：组员 C ==================== */

static int todoC(const char *cmd)
{
    fprintf(stderr, "[TODO] gitlet %s is assigned to member C (not implemented yet).\n", cmd);
    return -1;
}

int gitletBranch(const char *branch_name)
{
    (void)branch_name;
    /* TODO(C)：重名 -> "A branch with that name already exists."
     * 否则在新分支文件里写当前 HEAD 哈希。 */
    return todoC("branch");
}

int gitletRmBranch(const char *branch_name)
{
    (void)branch_name;
    /* TODO(C)：不存在 -> "A branch with that name does not exist."
     * 删除当前分支 -> "Cannot remove the current branch." */
    return todoC("rm-branch");
}

int gitletCheckoutBranch(const char *branch_name)
{
    (void)branch_name;
    /* TODO(C)：不存在 -> "No such branch: <name>."
     * 已在当前分支 -> "No need to checkout the current branch."
     * 会被覆盖的未跟踪文件 -> "There is an untracked file in the way; delete it, or add and commit it first."
     * 否则：clearWorkingDirectory() -> 用目标分支快照 restoreBlobToFile() -> 切换 current_branch */
    return todoC("checkout <branch>");
}

int gitletCheckoutFile(const char *commit_id, const char *filepath)
{
    (void)commit_id;
    (void)filepath;
    /* TODO(C)：commit 不存在 -> "No commit with that id exists."
     * 文件不在该提交 -> "File does not exist in that commit."
     * 只覆盖工作区文件，不改暂存区。 */
    return todoC("checkout <commit> -- <file>");
}

int gitletCheckoutHeadFile(const char *filepath)
{
    (void)filepath;
    /* TODO(C)：从 HEAD 快照恢复单个文件到工作区；不在快照里 -> "File does not exist in that commit." */
    return todoC("checkout -- <file>");
}

int gitletReset(const char *commit_id)
{
    (void)commit_id;
    /* TODO(C)：不存在 -> "No commit with that id exists."
     * 否则：当前分支指针改指向该提交 -> clearWorkingDirectory() -> 写回该提交快照 -> 清空暂存区；
     * 未跟踪文件要保留（先收集再排除）。 */
    return todoC("reset");
}

int gitletMerge(const char *branch_name)
{
    (void)branch_name;
    /* TODO(C)：前置检查：分支不存在 / 合并自己 / 目标已是当前分支祖先 / 有未提交改动
     * 三种正常情况：already up to date（不产生提交）、fast-forward（"Current branch fast-forwarded."）、
     * 真合并（双父提交，消息 "Merged <branch> into <current>."；冲突按简化实现处理）。
     * 可用 isAncestor() / findCommonAncestor() 完成判定。 */
    return todoC("merge");
}

/* ==================== 8. 远程命令（加分项） ==================== */

int gitletAddRemote(const char *remote_name, const char *remote_path)
{
    (void)remote_name;
    (void)remote_path;
    fprintf(stderr, "[TODO] gitlet add-remote is an extra-credit command.\n");
    return -1;
}

int gitletRmRemote(const char *remote_name)
{
    (void)remote_name;
    fprintf(stderr, "[TODO] gitlet rm-remote is an extra-credit command.\n");
    return -1;
}

int gitletPush(const char *remote_name, const char *remote_branch_name)
{
    (void)remote_name;
    (void)remote_branch_name;
    fprintf(stderr, "[TODO] gitlet push is an extra-credit command.\n");
    return -1;
}

int gitletFetch(const char *remote_name, const char *remote_branch_name)
{
    (void)remote_name;
    (void)remote_branch_name;
    fprintf(stderr, "[TODO] gitlet fetch is an extra-credit command.\n");
    return -1;
}

int gitletPull(const char *remote_name, const char *remote_branch_name)
{
    (void)remote_name;
    (void)remote_branch_name;
    fprintf(stderr, "[TODO] gitlet pull is an extra-credit command.\n");
    return -1;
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
    (void)commit_hash;
    (void)target_gitlet_dir;
    fprintf(stderr, "[TODO] copyCommitAndAncestors is an extra-credit helper.\n");
    return -1;
}

int copyBlob(const char *blob_hash, const char *target_gitlet_dir)
{
    (void)blob_hash;
    (void)target_gitlet_dir;
    fprintf(stderr, "[TODO] copyBlob is an extra-credit helper.\n");
    return -1;
}

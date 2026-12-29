/*
 * gitlet_main.c —— 命令行入口与命令分发
 * 组长负责：只做参数解析与调度，不写业务逻辑。
 */

#include "gitlet.h"

#include <stdio.h>
#include <string.h>

static void usage(void)
{
    fprintf(stderr,
            "Usage:\n"
            "  gitlet init\n"
            "  gitlet add <file>\n"
            "  gitlet commit <message>\n"
            "  gitlet rm <file>\n"
            "  gitlet log | global-log | status\n"
            "  gitlet find <message>\n"
            "  gitlet checkout -- <file>\n"
            "  gitlet checkout <commit> -- <file>\n"
            "  gitlet checkout <branch>\n"
            "  gitlet branch <name> | rm-branch <name>\n"
            "  gitlet reset <commit>\n"
            "  gitlet merge <branch>\n");
}

int main(int argc, char *argv[])
{
    const char *cmd;

    if (argc < 2) {
        fprintf(stderr, "Please enter a command.\n");
        return -1;
    }
    cmd = argv[1];

    /* init 不需要仓库已存在 */
    if (strcmp(cmd, "init") == 0) {
        if (argc != 2) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletInit();
    }

    if (!repoExists()) {
        fprintf(stderr, "Not in an initialized Gitlet directory.\n");
        return -1;
    }

    if (strcmp(cmd, "add") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletAdd(argv[2]);
    }

    if (strcmp(cmd, "commit") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletCommit(argv[2]);
    }

    if (strcmp(cmd, "rm") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletRm(argv[2]);
    }

    if (strcmp(cmd, "log") == 0) {
        return gitletLog();
    }

    if (strcmp(cmd, "global-log") == 0) {
        return gitletGlobalLog();
    }

    if (strcmp(cmd, "status") == 0) {
        return gitletStatus();
    }

    if (strcmp(cmd, "find") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletFind(argv[2]);
    }

    if (strcmp(cmd, "checkout") == 0) {
        /* 三种形式：
         *   checkout -- <file>                  argc==4 且 argv[2]=="--"
         *   checkout <commit> -- <file>         argc==5 且 argv[3]=="--"
         *   checkout <branch>                   argc==3                 */
        if (argc == 4 && strcmp(argv[2], "--") == 0) {
            return gitletCheckoutHeadFile(argv[3]);
        }
        if (argc == 5 && strcmp(argv[3], "--") == 0) {
            return gitletCheckoutFile(argv[2], argv[4]);
        }
        if (argc == 3) {
            return gitletCheckoutBranch(argv[2]);
        }
        fprintf(stderr, "Incorrect operands.\n");
        return -1;
    }

    if (strcmp(cmd, "branch") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletBranch(argv[2]);
    }

    if (strcmp(cmd, "rm-branch") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletRmBranch(argv[2]);
    }

    if (strcmp(cmd, "reset") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletReset(argv[2]);
    }

    if (strcmp(cmd, "merge") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletMerge(argv[2]);
    }

    /* 加分项：远程命令 */
    if (strcmp(cmd, "add-remote") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletAddRemote(argv[2], argv[3]);
    }

    if (strcmp(cmd, "rm-remote") == 0) {
        if (argc != 3) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletRmRemote(argv[2]);
    }

    if (strcmp(cmd, "push") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletPush(argv[2], argv[3]);
    }

    if (strcmp(cmd, "fetch") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletFetch(argv[2], argv[3]);
    }

    if (strcmp(cmd, "pull") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Incorrect operands.\n");
            return -1;
        }
        return gitletPull(argv[2], argv[3]);
    }

    if (strcmp(cmd, "help") == 0) {
        usage();
        return 0;
    }

    fprintf(stderr, "No command with that name exists.\n");
    return -1;
}

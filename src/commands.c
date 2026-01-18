#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#include "commands.h"
#include "utilities.h"

#define HISTORY_SIZE 1000

// History is in its own source file
char *built_in_commands[] = {"exit", "echo",    "type", "pwd",
                             "cd",   "history", NULL};

void echo_command(char *argv[]) {
    int i = 1;
    if (argv[i] != NULL)
        printf("%s", argv[i++]);

    while (argv[i] != NULL) {
        printf(" %s", argv[i++]);
    }
    printf("\n");
}

void type_command(char *argv[], int argc) {
    if (argc < 2) {
        printf("too few arguments\n");
        return;
    }
    char *command = argv[1];

    int i = 0;
    while (built_in_commands[i] != NULL) {
        if (strcmp(command, built_in_commands[i]) == 0) {
            printf("%s is a shell builtin\n", command);
            return;
        }
        i++;
    }

    char path[PATH_MAX];
    if (find_exe_path(command, path) == 0) {
        printf("%s is %s\n", command, path);
        return;
    }

    printf("%s: not found\n", command);
}

void pwd_command() {
    char cwd[PATH_MAX];
    getcwd(cwd, sizeof(cwd));
    printf("%s\n", cwd);
}

void cd_command(char *argv[], int argc) {
    if (argc < 2) {
        printf("too few arguments\n");
        return;
    }
    char *dir = argv[1];

    if (strcmp(dir, "~") == 0)
        dir = getenv("HOME");

    if (chdir(dir) != 0)
        printf("cd: %s: No such file or directory\n", dir);
}

void exit_command(History *hist) {
    update_history_env(hist);
    exit(0);
}

void not_builtin_command(char *argv[]) {
    char exe_path[PATH_MAX];
    if (find_exe_path(argv[0], exe_path) != 0) {
        printf("%s: command not found\n", argv[0]);
        return;
    }

    if (!fork()) {
        execv(exe_path, argv);
    } else {
        wait(NULL);
    }
}

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

// Utilities
int command_name(char *command, char *type) {
    return strncmp(command, type, strcspn(command, " ")) == 0;
}

int find_exe_path(char *executable_name, char *executable_path) {
    char *original_path = getenv("PATH");
    char *path_copy = strdup(original_path);

    char *saveptr;
    char *dir_path = strtok_r(path_copy, ":", &saveptr);

    DIR *dir;
    struct dirent *entry;

    while (dir_path != NULL) {
        dir = opendir(dir_path);

        if (dir == NULL) {
            dir_path = strtok_r(NULL, ":", &saveptr);
            continue;
        }

        while ((entry = readdir(dir)) != NULL) {
            char *entry_name = entry->d_name;

            if (strcmp(entry_name, executable_name) != 0)
                continue;

            char entry_path[PATH_MAX];
            snprintf(entry_path, sizeof(entry_path), "%s/%s", dir_path,
                     entry_name);

            if (access(entry_path, X_OK) == 0) {
                free(path_copy);
                closedir(dir);

                strncpy(executable_path, entry_path, PATH_MAX);

                return 0; // success
            }
        }

        closedir(dir);

        dir_path = strtok_r(NULL, ":", &saveptr);
    }

    free(path_copy);

    return -1; // failure
}

// Process Commands
void process_echo(char *arguments) { printf("%s\n", arguments); }

void process_type(char *arguments) {
    char *builtInCommands[] = {"exit", "echo", "type", "pwd", "cd", NULL};

    int i = 0;
    while (builtInCommands[i] != NULL) {
        if (strcmp(arguments, builtInCommands[i]) == 0) {
            printf("%s is a shell builtin\n", arguments);
            return;
        }
        i++;
    }

    char path[PATH_MAX];
    if (find_exe_path(arguments, path) == 0) {
        printf("%s is %s\n", arguments, path);
        return;
    }

    printf("%s: not found\n", arguments);
}

void process_not_builtin(char *command_line) {
    char exe_path[PATH_MAX];

    char *saveptr;
    char *token = strtok_r(command_line, " ", &saveptr);

    if (find_exe_path(token, exe_path) != 0) {
        printf("%s: command not found\n", command_line);
        return;
    }

    char *args[20];

    int i = 0;
    while (token != NULL) {
        args[i++] = token;
        token = strtok_r(NULL, " ", &saveptr);
    }
    args[i] = NULL;

    int status = fork();

    if (status == 0) {
        execv(exe_path, args);
    } else {
        wait(NULL);
    }
}

void process_pwd() {
    char cwd[PATH_MAX];
    getcwd(cwd, sizeof(cwd));
    printf("%s\n", cwd);
}

void process_cd(char *arguments) {
    if (strcmp(arguments, "~") == 0)
        arguments = getenv("HOME");

    if (chdir(arguments) != 0)
        printf("cd: %s: No such file or directory\n", arguments);
}

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);

    while (1) {
        // Prompt
        printf("$ ");

        // Read user command
        char command_line[1024];
        fgets(command_line, sizeof(command_line), stdin);
        command_line[strcspn(command_line, "\n")] = '\0';

        char *arguments = command_line + strcspn(command_line, " ") + 1;

        // Process
        if (command_name(command_line, "exit")) {
            return 0;
        } else if (command_name(command_line, "echo")) {
            process_echo(arguments);
        } else if (command_name(command_line, "type")) {
            process_type(arguments);
        } else if (command_name(command_line, "pwd")) {
            process_pwd();
        } else if (command_name(command_line, "cd")) {
            process_cd(arguments);
        } else {
            process_not_builtin(command_line);
        }
    }

    return 0;
}

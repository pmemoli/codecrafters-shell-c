#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Utilities
int command_name(char *command, char *type) {
    return strncmp(command, type, strcspn(command, " ")) == 0;
}

// Process Commands
void process_echo(char *arguments) { printf("%s\n", arguments); }

void process_type(char *arguments) {
    char *builtInCommands[3] = {"exit", "echo", "type"};

    int builtin = 0;
    int executable = 0;
    for (int i = 0; i < 3; i++) {
        if (strcmp(arguments, builtInCommands[i]) == 0) {
            printf("%s is a shell builtin\n", arguments);
            builtin = 1;
            break;
        }
    }

    if (builtin == 0) {
        char *original_path = getenv("PATH");
        char *path_copy = strdup(original_path);

        char *saveptr;
        char *dir_path = strtok_r(path_copy, ":", &saveptr);

        DIR *dir;
        struct dirent *entry;

        while (dir_path != NULL && executable == 0) {
            dir = opendir(dir_path);

            if (dir == NULL) {
                dir_path = strtok_r(NULL, ":", &saveptr);
                continue;
            }

            while ((entry = readdir(dir)) != NULL && executable == 0) {
                char *entry_name = entry->d_name;

                if (strcmp(entry_name, arguments) != 0)
                    continue;

                char entry_path[PATH_MAX];
                snprintf(entry_path, sizeof(entry_path), "%s/%s", dir_path,
                         entry_name);

                if (access(entry_path, X_OK) == 0) {
                    printf("%s is %s\n", arguments, entry_path);
                    executable = 1;
                }
            }

            closedir(dir);

            dir_path = strtok_r(NULL, ":", &saveptr);
        }

        free(path_copy);
    }

    if (builtin == 0 && executable == 0) {
        printf("%s: not found\n", arguments);
    }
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
        } else {
            printf("%s: command not found\n", command_line);
        }
    }

    return 0;
}

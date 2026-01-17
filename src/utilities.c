#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "utilities.h"

#define MAX_ARGS 20
#define HISTORY_SIZE 1000

int parse_args(char *str, char *argv[], int max_args) {
    int argc = 0;

    int in_squote = 0;
    int in_dquote = 0;
    while (*str && argc < max_args) {
        // Jump to first non-whitespace character
        while (*str == ' ')
            str++;

        if (!*str)
            break;

        // Process argument
        char *start = str;
        char *dest = str;

        while (*str) {
            int in_quote = in_dquote || in_squote;

            // Handles Escapes
            int escape_dquote =
                *(str + 1) && (*(str + 1) == '\\' || *(str + 1) == '"');

            if (*str == '\\' && !in_quote && *(str + 1)) {
                str++;
                *dest++ = *str++;
            } else if (*str == '\\' && in_dquote & escape_dquote) {
                str++;
                *dest++ = *str++;
            }
            // Handle Quotes
            else if (*str == '\'' && !in_dquote) {
                in_squote = !in_squote;
                str++;
            } else if (*str == '"' && !in_squote) {
                in_dquote = !in_dquote;
                str++;
            }
            // Break condition
            else if (*str == ' ' && !in_quote) {
                break;
            }
            // Update argument
            else
                *dest++ = *str++;
        }

        if (*str)
            str++;

        *dest = '\0';
        argv[argc++] = start;
    }

    argv[argc] = NULL;

    return argc;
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

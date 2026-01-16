#include <dirent.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#define MAX_ARGS 20
#define HISTORY_SIZE 1000

// Utilities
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

// Process Commands
void process_echo(char *argv[]) {
    int i = 1;
    if (argv[i] != NULL)
        printf("%s", argv[i++]);

    while (argv[i] != NULL) {
        printf(" %s", argv[i++]);
    }
    printf("\n");
}

void process_type(char *argv[], int argc) {
    if (argc < 2) {
        printf("too few arguments\n");
        return;
    }
    char *command = argv[1];

    char *builtInCommands[] = {"exit", "echo",    "type", "pwd",
                               "cd",   "history", NULL};

    int i = 0;
    while (builtInCommands[i] != NULL) {
        if (strcmp(command, builtInCommands[i]) == 0) {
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

void process_not_builtin(char *argv[]) {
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

void process_pwd() {
    char cwd[PATH_MAX];
    getcwd(cwd, sizeof(cwd));
    printf("%s\n", cwd);
}

void process_cd(char *argv[], int argc) {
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

// Uses a circular buffer
typedef struct {
    char *entries[HISTORY_SIZE];
    int start;
    int end;
    int start_append;
} History;

void add_history_entry(History *hist, char *entry) {
    hist->entries[hist->end] = strdup(entry);
    hist->end = (hist->end + 1) % HISTORY_SIZE;
    if (hist->end == hist->start) {
        free(hist->entries[hist->start]);
        hist->start = (hist->start + 1) % HISTORY_SIZE;
    }
}

void process_history(History *hist, char *argv[]) {
    char *mode = "print";

    if (argv[1] != NULL) {
        if (strcmp(argv[1], "-r") == 0)
            mode = "read";
        if (strcmp(argv[1], "-w") == 0)
            mode = "write";
        if (strcmp(argv[1], "-a") == 0)
            mode = "append";
    }

    // Read from file
    if (strcmp(mode, "read") == 0) {
        FILE *file = fopen(argv[2], "r");
        char buffer[1024];

        while (fgets(buffer, sizeof(buffer), file)) {
            buffer[strcspn(buffer, "\n")] = '\0';

            if (*buffer != '\0')
                add_history_entry(hist, buffer);
        }

        fclose(file);

        return;
    }

    // Write to file
    if (strcmp(mode, "write") == 0) {
        FILE *file = fopen(argv[2], "w");
        char buffer[1024];

        int i = hist->start;
        while (i != hist->end) {
            fprintf(file, "%s\n", hist->entries[i]);
            i = (i + 1) % HISTORY_SIZE;
        }

        fclose(file);

        return;
    }

    // Append to file
    if (strcmp(mode, "append") == 0) {
        FILE *file = fopen(argv[2], "a");
        char buffer[1024];

        int i = hist->start_append;
        while (i != hist->end) {
            fprintf(file, "%s\n", hist->entries[i]);
            i = (i + 1) % HISTORY_SIZE;
        }

        hist->start_append = hist->end;

        fclose(file);

        return;
    }

    // Print
    int i;
    if (argv[1] != NULL) {
        char *endptr;
        int n = strtol(argv[1], &endptr, 10);
        if (*endptr != '\0') {
            printf("numeric argument expected\n");
            return;
        }
        i = (hist->end - n) % HISTORY_SIZE;
    } else
        i = hist->start;

    while (i != hist->end) {
        printf("    %d  %s\n", i + 1, hist->entries[i]);
        i = (i + 1) % HISTORY_SIZE;
    }
}

void load_history_env(History *hist) {
    char *hist_path = getenv("HISTFILE");
    if (hist_path == NULL)
        return;

    char *argv[] = {"history", "-r", hist_path, NULL};
    process_history(hist, argv);
}

void update_history_env(History *hist) {
    char *hist_path = getenv("HISTFILE");
    if (hist_path == NULL)
        return;

    char *argv[] = {"history", "-w", hist_path, NULL};
    process_history(hist, argv);
}

void process_exit(History *hist) {
    update_history_env(hist);
    exit(0);
}

int apply_redirection(char *argv[]) {
    // Returns 0 for child, 1 for no redirection applied, 2 for parent
    for (int i = 0; argv[i] != NULL; i++) {
        int redirect_out_arg =
            strcmp(argv[i], ">") == 0 || strcmp(argv[i], "1>") == 0;
        int redirect_err_arg = strcmp(argv[i], "2>") == 0;

        int append_out_arg =
            strcmp(argv[i], ">>") == 0 || strcmp(argv[i], "1>>") == 0;
        int append_err_arg = strcmp(argv[i], "2>>") == 0;

        int redirect_stream = redirect_out_arg || redirect_err_arg;
        int append_stream = append_out_arg || append_err_arg;

        if (!(redirect_stream || append_stream) || argv[i + 1] == NULL)
            continue;

        FILE *redirected_stream;
        if (redirect_err_arg || append_err_arg)
            redirected_stream = stderr;
        else
            redirected_stream = stdout;

        char *mode;
        if (redirect_stream)
            mode = "w+";
        else
            mode = "a+";

        if (!fork()) {
            freopen(argv[i + 1], mode, redirected_stream);
            argv[i] = NULL;
            return 0;
        } else {
            wait(NULL);
            return 2;
        }
    }

    return 1;
}

int apply_pipes(char *argv[]) {
    // Returns 0 for child, 1 for no pipes applied, 2 for parent

    for (int i = 0; argv[i] != NULL; i++) {
        int pipe_arg = strcmp(argv[i], "|") == 0;
        if (!pipe_arg || argv[i + 1] == NULL)
            continue;

        int pfds[2];
        pipe(pfds);

        // Handles left command
        pid_t pid1 = fork();
        if (pid1 == 0) {
            dup2(pfds[1], STDOUT_FILENO);
            close(pfds[0]);
            close(pfds[1]);
            argv[i] = NULL;

            return 0;
        }

        // Handles right command
        pid_t pid2 = fork();
        if (pid2 == 0) {
            dup2(pfds[0], STDIN_FILENO);
            close(pfds[0]);
            close(pfds[1]);

            // Shift argv i + 1 places to the left
            int j = 0;
            int k = i + 1;
            while (argv[k] != NULL) {
                argv[j++] = argv[k++];
            }
            argv[j] = NULL;

            // Handle pipes recursively
            int status = apply_pipes(argv);
            if (status == 2) {
                exit(0);
            }

            return 0;
        }

        // Parent command (wait)
        close(pfds[0]);
        close(pfds[1]);
        wait(NULL);
        wait(NULL);

        return 2;
    }

    return 1;
}

int main() {
    setbuf(stdout, NULL);

    History hist = {0};
    load_history_env(&hist);

    char *line;
    while ((line = readline("$ ")) != NULL) {
        // Handles history
        add_history_entry(&hist, line);
        add_history(line);

        // Parses line
        if (*line == '\0') {
            free(line);
            continue;
        }

        char *argv[MAX_ARGS];
        int argc = parse_args(line, argv, MAX_ARGS);

        if (argc == 0)
            continue;

        // Handles redirection and pipes
        int redirection_status = apply_redirection(argv);
        int pipe_status = apply_pipes(argv);

        if (pipe_status == 2 || redirection_status == 2)
            continue;

        // Process commands
        char *command = argv[0];
        if (strcmp(command, "exit") == 0) {
            process_exit(&hist);
        } else if (strcmp(command, "echo") == 0) {
            process_echo(argv);
        } else if (strcmp(command, "type") == 0) {
            process_type(argv, argc);
        } else if (strcmp(command, "pwd") == 0) {
            process_pwd();
        } else if (strcmp(command, "cd") == 0) {
            process_cd(argv, argc);
        } else if (strcmp(command, "history") == 0) {
            process_history(&hist, argv);
        } else {
            process_not_builtin(argv);
        }

        free(line);

        // Kills child processes used on redirection and pipes
        if (redirection_status == 0 || pipe_status == 0)
            exit(0);
    }

    return 0;
}

#include <dirent.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#include "autocomplete.h"
#include "commands.h"
#include "history.h"
#include "plumbing.h"
#include "utilities.h"

#define MAX_ARGS 20

Trie *command_trie;

int tab_handler(int count, int key) {
    char *line = strdup(rl_line_buffer);

    greedy_autocomplete(command_trie, line);
    rl_replace_line(line, 0);
    rl_point = strlen(line);

    free(line);

    return 0;
}

int main() {
    setbuf(stdout, NULL);

    History hist = {0};
    load_history_env(&hist);

    command_trie = trie_init();
    insert_builtins(command_trie);
    insert_executables(command_trie);
    rl_bind_key('\t', tab_handler);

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

        // Handles redirection and pipes by creating processes
        int redirection_status = redirection_process(argv);
        int pipe_status = pipes_process(argv);

        // If parent process of redirection or pipes, continue
        if (pipe_status == 2 || redirection_status == 2)
            continue;

        // Process commands
        char *command = argv[0];
        if (strcmp(command, "exit") == 0) {
            exit_command(&hist);
        } else if (strcmp(command, "echo") == 0) {
            echo_command(argv);
        } else if (strcmp(command, "type") == 0) {
            type_command(argv, argc);
        } else if (strcmp(command, "pwd") == 0) {
            pwd_command();
        } else if (strcmp(command, "cd") == 0) {
            cd_command(argv, argc);
        } else if (strcmp(command, "history") == 0) {
            history_command(&hist, argv);
        } else {
            not_builtin_command(argv);
        }

        free(line);

        // Kills child processes used on redirection and pipes
        if (redirection_status == 0 || pipe_status == 0)
            exit(0);
    }

    return 0;
}

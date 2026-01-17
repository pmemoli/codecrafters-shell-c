#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#include "plumbing.h"

int redirection_process(char *argv[]) {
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

int pipes_process(char *argv[]) {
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
            int status = pipes_process(argv);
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

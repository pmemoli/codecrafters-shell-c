#include <dirent.h>
#include <readline/history.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wait.h>

#include "history.h"

void add_history_entry(History *hist, char *entry) {
    hist->entries[hist->end] = strdup(entry);
    hist->end = (hist->end + 1) % HISTORY_SIZE;
    if (hist->end == hist->start) {
        free(hist->entries[hist->start]);
        hist->start = (hist->start + 1) % HISTORY_SIZE;
    }
}

void history_command(History *hist, char *argv[]) {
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
    history_command(hist, argv);
    read_history(hist_path);
}

void update_history_env(History *hist) {
    char *hist_path = getenv("HISTFILE");
    if (hist_path == NULL)
        return;

    char *argv[] = {"history", "-w", hist_path, NULL};
    history_command(hist, argv);
}

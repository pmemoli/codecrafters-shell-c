#ifndef HISTORY_H
#define HISTORY_H

#define HISTORY_SIZE 1000

typedef struct {
    char *entries[HISTORY_SIZE];
    int start;
    int end;
    int start_append;
} History;

void add_history_entry(History *hist, char *entry);
void update_history_env(History *hist);
void load_history_env(History *hist);
void history_command(History *hist, char *argv[]);

#endif

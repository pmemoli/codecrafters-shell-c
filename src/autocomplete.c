#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "autocomplete.h"
#include "commands.h"

Trie *trie_init() {
    Trie *node = calloc(1, sizeof(Trie));
    return node;
}

void trie_insert(Trie *root, char *word) {
    while (*word) {
        char index = *word;
        if (!root->children[index])
            root->children[index] = trie_init();
        root = root->children[index];
        word++;
    }

    root->is_end_of_word = 1;
}

int trie_search(Trie *root, char *word) {
    while (*word && root) {
        root = root->children[*word];
        word++;
    }

    return !*word && root && root->is_end_of_word;
}

void trie_free(Trie *root) {
    if (!root)
        return;

    for (int i = 0; i < CHAR_SIZE; i++) {
        trie_free(root->children[i]);
    }

    free(root);
}

void insert_builtins(Trie *root) {
    int i = 0;
    while (built_in_commands[i] != NULL) {
        trie_insert(root, built_in_commands[i++]);
    }
}

void insert_executables(Trie *root) {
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

            char entry_path[PATH_MAX];
            snprintf(entry_path, sizeof(entry_path), "%s/%s", dir_path,
                     entry_name);
            if (access(entry_path, X_OK) == 0) {
                trie_insert(root, entry_name);
            }
        }

        dir_path = strtok_r(NULL, ":", &saveptr);
        closedir(dir);
    }

    free(path_copy);
}

Trie *prefix_node(Trie *root, char *prefix) {
    while (*prefix && root) {
        root = root->children[*prefix];
        prefix++;
    }

    return root;
}

void greedy_autocomplete(Trie *root, char *line) {
    Trie *node = prefix_node(root, line);
    if (!node) {
        printf("%c", '\a');
        return;
    }

    char extension[100];
    int i = 0;

    while (!node->is_end_of_word) {
        for (int j = 0; j < CHAR_SIZE; j++) {
            if (node->children[j]) {
                extension[i++] = j;
                node = node->children[j];
                break;
            }
        }
    }
    extension[i] = '\0';
    strcat(extension, " ");

    line = realloc(line, strlen(line) + strlen(extension) + 1);
    strcat(line, extension);
}

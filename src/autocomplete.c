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

void trie_insert(Trie *root, const char *word) {
    while (*word) {
        char index = *word;
        if (!root->children[index])
            root->children[index] = trie_init();
        root = root->children[index];
        word++;
    }

    root->is_end_of_word = 1;
}

int trie_search(Trie *root, const char *word) {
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

Trie *prefix_node(Trie *root, const char *prefix) {
    while (*prefix && root) {
        root = root->children[*prefix];
        prefix++;
    }

    return root;
}

char *autocomplete_generator_aux(Trie *root, const char *prefix, int *state) {
    if (root->is_end_of_word) {
        if (*state == 0)
            return strdup(prefix);
        else
            (*state)--;
    }

    int prefix_len = strlen(prefix);

    for (int i = 0; i < CHAR_SIZE; i++) {
        if (!root->children[i])
            continue;

        char extension[256];
        strcpy(extension, prefix);
        extension[prefix_len] = i;
        extension[prefix_len + 1] = '\0';

        char *word =
            autocomplete_generator_aux(root->children[i], extension, state);

        if (word)
            return word;
    }

    return NULL;
}

char *autocomplete_generator(Trie *root, const char *prefix, int *state) {
    Trie *node = prefix_node(root, prefix);
    if (!node)
        return NULL;

    return autocomplete_generator_aux(node, prefix, state);
}

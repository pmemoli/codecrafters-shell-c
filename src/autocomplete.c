#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "autocomplete.h"
#include "commands.h"

Trie *trie_init() {
    Trie *node = calloc(1, sizeof(Trie));
    return node;
}

void trie_insert(Trie *root, char *word) {
    while (*word) {
        char index = *word - 'a';
        if (!root->children[index])
            root->children[index] = trie_init();
        root = root->children[index];
        word++;
    }

    root->is_end_of_word = 1;
}

int trie_search(Trie *root, char *word) {
    while (*word && root) {
        root = root->children[*word - 'a'];
        word++;
    }

    return !*word && root && root->is_end_of_word;
}

void trie_free(Trie *root) {
    if (!root)
        return;

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        trie_free(root->children[i]);
    }

    free(root);
}

void insert_builtins(Trie *root) {
    int i = 0;
    while (built_in_commands[i] != NULL) {
        printf("%s\n", built_in_commands[i]);
        trie_insert(root, built_in_commands[i++]);
    }
}

Trie *prefix_node(Trie *root, char *prefix) {
    while (*prefix && root) {
        root = root->children[*prefix - 'a'];
        prefix++;
    }

    return root;
}

void greedy_autocomplete(Trie *root, char *line) {
    Trie *node = prefix_node(root, line);
    if (!node)
        return;

    char extension[100];
    int i = 0;

    while (!node->is_end_of_word) {
        for (int j = 0; j < ALPHABET_SIZE; j++) {
            if (node->children[j]) {
                extension[i++] = j + 'a';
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

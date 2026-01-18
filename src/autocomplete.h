#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#define CHAR_SIZE 256

typedef struct Trie {
    struct Trie *children[CHAR_SIZE];
    int is_end_of_word;
} Trie;

Trie *trie_init();
void trie_insert(Trie *root, const char *word);
int trie_search(Trie *root, const char *word);
void trie_free(Trie *root);

void insert_builtins(Trie *root);
void insert_executables(Trie *root);
char *autocomplete_generator(Trie *root, const char *prefix, int *state);

#endif

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);

    while (1) {
        printf("$ ");

        char userCommand[1024]; // string of up to 1024 characters
        fgets(userCommand, sizeof(userCommand), stdin);
        userCommand[strcspn(userCommand, "\n")] = '\0';

        if (strcmp(userCommand, "exit") == 0) {
            return 0;
        } else if (strncmp(userCommand, "echo ", 5) == 0) {
            printf("%s\n", userCommand + 5);
        } else {
            printf("%s: command not found\n", userCommand);
        }
    }

    return 0;
}

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {
    // Flush after every printf
    setbuf(stdout, NULL);

    // TODO: Uncomment the code below to pass the first stage
    printf("$ ");

    char userCommand[1024]; // string of up to 1024 characters
    fgets(userCommand, sizeof(userCommand), stdin);
    userCommand[strcspn(userCommand, "\n")] = '\0';

    printf("%s: command not found\n", userCommand);

    return 0;
}

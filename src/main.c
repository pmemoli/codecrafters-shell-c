#include <stdio.h>
#include <string.h>

int commandName(char *command, char *type) {
    return strncmp(command, type, strcspn(command, " ")) == 0;
}

void processEcho(char *arguments) { printf("%s\n", arguments); }

void processType(char *arguments) {
    char *builtInCommands[3] = {"exit", "echo", "type"};

    int found = 0;
    for (int i = 0; i < 3; i++) {
        if (strcmp(arguments, builtInCommands[i]) == 0) {
            printf("%s is a shell builtin\n", arguments);
            found = 1;
            break;
        }
    }
    if (found == 0) {
        printf("%s: not found\n", arguments);
    }
}

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);

    while (1) {
        // Prompt
        printf("$ ");

        // Read user command
        char commandLine[1024];
        fgets(commandLine, sizeof(commandLine), stdin);
        commandLine[strcspn(commandLine, "\n")] = '\0';

        char *arguments = commandLine + strcspn(commandLine, " ") + 1;

        // Process
        if (commandName(commandLine, "exit")) {
            return 0;
        } else if (commandName(commandLine, "echo")) {
            processEcho(arguments);
        } else if (commandName(commandLine, "type")) {
            processType(arguments);
        } else {
            printf("%s: command not found\n", commandLine);
        }
    }

    return 0;
}

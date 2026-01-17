#ifndef COMMANDS_H
#define COMMANDS_H

#include "history.h"

extern char *built_in_commands[];

void not_builtin_command(char *argv[]);
void exit_command(History *hist);
void echo_command(char *argv[]);
void type_command(char *argv[], int argc);
void pwd_command();
void cd_command(char *argv[], int argc);

#endif

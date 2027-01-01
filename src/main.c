#define _POSIX_C_SOURCE 200809L

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "parser.h"

#define SHELL_NAME "angel-shell"

static void print_prompt(void)
{
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof cwd) == NULL)
    {
        perror(SHELL_NAME ": getcwd");
        strcpy(cwd, "?");
    }

    printf("%s:%s> ", SHELL_NAME, cwd);
    fflush(stdout); /* sin '\n' el prompt se quedaría en el búfer */
}

int main(void)
{
    char *line = NULL; /* getline() la reserva y la agranda */
    size_t capacity = 0;
    int exit_status = EXIT_SUCCESS;

    for (;;)
    {
        print_prompt();

        if (getline(&line, &capacity, stdin) == -1)
        {
            if (feof(stdin))
            {
                putchar('\n'); /* Ctrl+D */
            }
            else
            {
                perror(SHELL_NAME ": getline");
                exit_status = EXIT_FAILURE;
            }
            break;
        }

        Command cmd;
        ParseStatus status = parse_line(line, &cmd);

        if (status == PARSE_EMPTY)
        {
            continue;
        }
        if (status != PARSE_OK)
        {
            fprintf(stderr, "%s: %s\n", SHELL_NAME, parse_error_message(status));
            continue;
        }

        /* TEMPORAL: se sustituye al añadir builtins y executor */
        if (strcmp(cmd.argv[0], "exit") == 0)
        {
            break;
        }
        for (int i = 0; i < cmd.argc; i++)
        {
            printf("argv[%d] = \"%s\"\n", i, cmd.argv[i]);
        }
        printf("background = %d\n", cmd.background);
    }

    free(line);
    return exit_status;
}
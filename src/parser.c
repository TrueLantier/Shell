#define _POSIX_C_SOURCE 200809L

#include <string.h>

#include "parser.h"

#define DELIMITERS " \t\r\n"

ParseStatus parse_line(char *line, Command *cmd)
{
    cmd->argc = 0;
    cmd->background = 0;
    cmd->argv[0] = NULL;

    /* Quitar espacios y el salto de línea del final */
    size_t len = strlen(line);
    while (len > 0 && strchr(DELIMITERS, line[len - 1]) != NULL)
    {
        line[--len] = '\0';
    }

    if (len == 0)
    {
        return PARSE_EMPTY;
    }

    /* '&' final: sirve tanto "sleep 30 &" como "sleep 30&" */
    if (line[len - 1] == '&')
    {
        cmd->background = 1;
        line[--len] = '\0';
    }

    /* Cualquier otro '&' está mal colocado */
    if (strchr(line, '&') != NULL)
    {
        return PARSE_BAD_AMPERSAND;
    }

    char *saveptr = NULL;
    for (char *token = strtok_r(line, DELIMITERS, &saveptr);
         token != NULL;
         token = strtok_r(NULL, DELIMITERS, &saveptr))
    {
        if (cmd->argc == MAX_ARGS)
        {
            return PARSE_TOO_MANY_ARGS;
        }
        cmd->argv[cmd->argc++] = token;
        cmd->argv[cmd->argc] = NULL;
    }

    /* La línea era solo "&" */
    if (cmd->argc == 0)
    {
        return PARSE_BAD_AMPERSAND;
    }

    return PARSE_OK;
}

const char *parse_error_message(ParseStatus status)
{
    switch (status)
    {
    case PARSE_TOO_MANY_ARGS:
        return "demasiados argumentos";
    case PARSE_BAD_AMPERSAND:
        return "error de sintaxis: '&' solo puede ir al final de un comando";
    default:
        return "sin error";
    }
}
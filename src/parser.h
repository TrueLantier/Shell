#ifndef PARSER_H
#define PARSER_H

/* Máximo de palabras por línea, contando el nombre del comando */
#define MAX_ARGS 64

typedef struct
{
    char *argv[MAX_ARGS + 1]; /* termina en NULL, listo para execvp() */
    int argc;
    int background; /* 1 si la línea terminaba en '&' */
} Command;

typedef enum
{
    PARSE_OK,
    PARSE_EMPTY,
    PARSE_TOO_MANY_ARGS,
    PARSE_BAD_AMPERSAND
} ParseStatus;

/*
 * Divide 'line' en argumentos separados por espacios o tabuladores.
 * MODIFICA 'line': los punteros de cmd->argv apuntan dentro de ella,
 * así que cmd solo es válido mientras 'line' no cambie ni se libere.
 */
ParseStatus parse_line(char *line, Command *cmd);

/* Mensaje para los estados de error */
const char *parse_error_message(ParseStatus status);

#endif
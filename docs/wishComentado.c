/*
 * wish.c - Implementación de un shell básico de Unix llamado "wish".
 *
 * Características:
 *   - Modo interactivo (sin argumentos) o modo batch (con un archivo).
 *   - Built-ins: cd, path, exit.
 *   - Ejecución de programas externos con fork + execv.
 *   - Redirección de salida con ">".
 *   - Concurrencia parcial con "&".
 *
 * NOTA: Es un proyecto académico con varias limitaciones y bugs conocidos;
 * se han marcado con "BUG" o "NOTA" en los puntos relevantes.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <ctype.h>

/* Tamaño del buffer usado para leer líneas de comando. */
int BSIZE = 512;

/* Mensaje de error genérico que se escribe en stderr. */
char ERROR_MESSAGE[128] = "An error has occurred\n";

/* Indica si estamos en modo batch (1) o interactivo (0). */
int batch = 0;

/* Indica si el usuario ha usado el built-in "path". */
int pathChanged = 0;

/* Directorio actual de búsqueda de ejecutables (cuando hay uno solo). */
char *path;

/* Indica si la redirección está activa y hay que restaurar stdout. */
int CLOSED = 0;

/* Indica que "path" se dejó vacío: no se ejecutan comandos externos. */
int pathEmpty = 0;

/* Almacena múltiples directorios de búsqueda cuando se usa "path dir1 dir2...". */
char multiPath[512][512];

/* Número de directorios almacenados en multiPath. */
int numberMultiPath = 0;

/*
 * checkOnlySpace - Comprueba si el buffer contiene algún carácter
 * que no sea espacio en blanco.
 *
 * Devuelve 1 si hay al menos un carácter no-espacio, 0 si todo son espacios.
 * (El nombre es un poco confuso: realmente devuelve "hay contenido no-espacio".)
 */
int checkOnlySpace(char *buffer)
{
        int flag = 0;
        for (int i = 0; i < strlen(buffer); i++)
        {
                if (isspace(buffer[i]) == 0)
                {
                        flag = 1;
                        break;
                }
        }
        return flag;
}

/*
 * printError - Escribe el mensaje de error en stderr y termina el proceso.
 *
 * NOTA: Al hacer exit(1), termina TODO el shell, no solo el comando actual.
 * En un shell real solo debería fallar el comando, no el intérprete.
 */
void printError()
{
        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
        exit(1);
}

/*
 * printPrompt - Muestra el prompt "wish> " en stdout.
 */
void printPrompt()
{
        write(STDOUT_FILENO, "wish> ", strlen("wish> "));
}

/*
 * newProcess - Crea un proceso hijo y ejecuta un programa externo.
 *
 * myargs: array de argumentos terminado en NULL (myargs[0] = comando).
 *
 * Comportamiento:
 *   - En el padre devuelve el PID del hijo (o -1 si fork falla).
 *   - En el hijo:
 *       * Si pathEmpty == 1, no hace nada (el llamador ya debería haber
 *         evitado llamar a esta función en ese caso).
 *       * Si no se ha usado "path", busca en /bin/ y luego en /usr/bin/.
 *       * Si se usó "path" con un solo directorio, busca ahí.
 *       * Si se usó "path" con varios directorios, itera sobre multiPath.
 *       * Ejecuta el binario con execv.
 */
int newProcess(char *myargs[])
{
        int rc = fork();
        if (rc < 0)
        { /* Error en fork */
                printError();
                exit(1);
        }
        else if (rc == 0 && pathEmpty != 1)
        { /* Proceso hijo */
                if (pathChanged == 0)
                {
                        /* Búsqueda por defecto: /bin/ y luego /usr/bin/ */
                        path = strdup("/bin/");
                        path = strcat(path, myargs[0]);
                        if (access(path, X_OK) != 0 && pathChanged == 0)
                        {
                                path = strdup("/usr/bin/");
                                path = strcat(path, myargs[0]);
                                if (access(path, X_OK) != 0)
                                {
                                        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                                        exit(0);
                                }
                        }
                }
                else if (pathChanged == 1 && numberMultiPath == 0)
                {
                        /* Un solo directorio configurado con "path dir" */
                        path = strcat(path, myargs[0]);
                        if (access(path, X_OK) != 0)
                        {
                                write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                                exit(0);
                        }
                }
                else
                {
                        /* Varios directorios configurados con "path d1 d2 ..." */
                        for (int x = 0; x < numberMultiPath; x++)
                        {
                                strcat(multiPath[x], myargs[0]);
                                if (access(multiPath[x], X_OK) == 0)
                                {
                                        strcpy(path, multiPath[x]);
                                        break;
                                }
                        }
                        /* NOTA: si no se encuentra en ningún directorio,
                         * se ejecuta execv con el último path probado y fallará.
                         * No se valida explícitamente que se haya encontrado. */
                }
                if (execv(path, myargs) == -1)
                { /* execv falló */
                        printError();
                        exit(0);
                }
        }
        else
        {
                /* Proceso padre: simplemente devuelve el PID del hijo. */
                int returnStatus = 0;
        }
        return rc;
}

/*
 * preProcess - Analiza y ejecuta una línea de comando.
 *
 * Pasos:
 *   1. Si la línea contiene ">", configura la redirección de stdout/stderr.
 *   2. Tokeniza la línea y ejecuta:
 *        - Built-ins: cd, path, exit.
 *        - Comando externo: newProcess.
 *   3. Si hubo redirección, restaura stdout.
 *
 * Devuelve el PID del hijo si se lanzó un proceso externo, o un valor
 * indeterminado en otros casos (NOTA: no siempre se inicializa rc).
 */
int preProcess(char *buffer)
{
        int stdout_copy = 0;
        int rc;

        /* ---------- 1. Manejo de redirección ">" ---------- */
        if (strstr(buffer, ">") != NULL)
        {
                int a = 0;

                /* Primer tokenizado para contar cuántos tokens hay tras ">" */
                char *multiRedirect[sizeof(char) * 512];
                multiRedirect[0] = strtok(strdup(buffer), " \n\t>");
                while (multiRedirect[a] != NULL)
                {
                        a++;
                        multiRedirect[a] = strtok(NULL, " \n\t>");
                }
                if (a == 1)
                { /* Solo ">" sin archivo */
                        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        exit(0);
                }

                /* Segundo tokenizado: separa comando y archivo destino */
                int i = 0;
                char *myargs[sizeof(buffer)];
                myargs[0] = strtok(buffer, "\n\t>");
                while (myargs[i] != NULL)
                {
                        i++;
                        myargs[i] = strtok(NULL, " \n\t>");
                }
                if (i > 2)
                { /* Demasiados tokens alrededor de ">" */
                        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        exit(0);
                }

                /* Tokeniza el nombre del archivo destino (debería ser 1 token) */
                int x = 0;
                char *tokenize[sizeof(myargs[1])];
                tokenize[0] = strtok(myargs[1], " \n\t");
                while (tokenize[x] != NULL)
                {
                        x++;
                        tokenize[x] = strtok(NULL, " \n\t");
                }

                /* Abre el archivo destino y redirige stdout y stderr */
                char *fout = strdup(tokenize[0]);
                stdout_copy = dup(1);
                int out = open(fout, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                /* NOTA/BUG: se abre el archivo DOS veces; "error" no se usa
                 * más que para comprobar que no sea -1. */
                int error = open(fout, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                fflush(stdout);
                dup2(out, STDOUT_FILENO);
                dup2(out, STDERR_FILENO);
                close(out);
                CLOSED = 1;
                if (out == -1 || error == -1 || x > 1 || i > 2)
                {
                        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        exit(0);
                }
                myargs[i + 1] = NULL;
                tokenize[x + 1] = NULL;
                /* Deja en buffer solo el comando (sin el ">" ni el archivo) */
                strcpy(buffer, myargs[0]);
        }

        /* ---------- 2. Tokenización y despacho del comando ---------- */
        if (buffer[0] != '\0' && buffer[0] != '\n')
        {
                char *command[sizeof(buffer)];
                command[0] = strtok(buffer, " \t\n");
                int p = 0;
                while (command[p] != NULL)
                {
                        p++;
                        command[p] = strtok(NULL, " \n\t");
                }
                command[p + 1] = NULL;

                /* --- Built-in: cd --- */
                if (strcmp(command[0], "cd") == 0)
                {
                        if (p == 2)
                        {
                                if (chdir(command[1]) != 0)
                                {
                                        write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                                }
                        }
                        else
                        { /* cd sin argumentos o con demasiados */
                                write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        }
                }
                /* --- Built-in: path --- */
                else if (strcmp(command[0], "path") == 0)
                {
                        pathChanged = 1;
                        if (p == 2)
                        {
                                /* Un solo directorio */
                                pathEmpty = 0;
                                path = strdup(command[1]);
                                if (path[strlen(path) - 1] != '/')
                                {
                                        strcat(path, "/");
                                }
                        }
                        else if (p == 1)
                        {
                                /* "path" sin argumentos: vacía la búsqueda */
                                pathEmpty = 1;
                        }
                        else
                        {
                                /* Varios directorios */
                                pathEmpty = 0;
                                for (int i = 1; i < p; i++)
                                {
                                        char *temp = strdup(command[i]);
                                        if (temp[strlen(temp) - 1] != '/')
                                                strcat(temp, "/");
                                        strcpy(multiPath[i - 1], temp);
                                        numberMultiPath++;
                                }
                                /* Código de depuración comentado por el autor:
                                //printf("%d\n", numberMultiPath);
                                //for(int i=0;i<numberMultiPath;i++)
                                //        printf("%s\n", multiPath[i]);
                                */
                        }
                }
                /* --- Built-in: exit --- */
                else if (strcmp(command[0], "exit") == 0)
                {
                        if (p == 1)
                        {
                                exit(0);
                        }
                        else
                        {
                                write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        }
                }
                /* --- Comando externo --- */
                else
                {
                        if (pathEmpty == 1)
                                write(STDERR_FILENO, ERROR_MESSAGE, strlen(ERROR_MESSAGE));
                        else
                                rc = newProcess(command);
                }
        }

        /* ---------- 3. Restaurar stdout tras redirección ---------- */
        if (CLOSED == 1)
        {
                dup2(stdout_copy, 1);
                close(stdout_copy);
                /* NOTA: no se restaura stderr (fd 2), solo stdout. */
        }
        return rc;
}

/*
 * main - Punto de entrada del shell.
 *
 * - Sin argumentos: modo interactivo (stdin).
 * - Un argumento: modo batch (archivo).
 * - Más de un argumento: error.
 *
 * Bucle principal: lee líneas, ignora líneas vacías, detecta "&" para
 * concurrencia y llama a preProcess.
 */
int main(int argc, char *argv[])
{
        FILE *file = NULL;
        path = (char *)malloc(BSIZE);
        char buffer[BSIZE];

        /* ---------- Selección de modo ---------- */
        if (argc == 1)
        { /* Modo interactivo */
                file = stdin;
                printPrompt();
        }
        else if (argc == 2)
        { /* Modo batch */
                char *bFile = strdup(argv[1]);
                file = fopen(bFile, "r");
                if (file == NULL)
                {
                        printError();
                }
                batch = 1;
        }
        else
        {
                printError();
        }

        /* ---------- Bucle principal de lectura ---------- */
        while (fgets(buffer, BSIZE, file))
        {
                CLOSED = 0;

                /* Ignorar líneas que solo contienen espacios */
                if (checkOnlySpace(buffer) == 0)
                {
                        continue;
                }

                /* ---------- Concurrencia con "&" ---------- */
                if (strstr(buffer, "&") != NULL)
                {
                        int j = 0;
                        char *myargs[sizeof(buffer)];
                        myargs[0] = strtok(buffer, "\n\t&");
                        while (myargs[j] != NULL)
                        {
                                j++;
                                myargs[j] = strtok(NULL, "\n\t&");
                        }
                        myargs[j + 1] = NULL;

                        int pid[j];
                        for (int i = 0; i < j; i++)
                        {
                                pid[i] = preProcess(myargs[i]);

                                /* BUG: el bucle usa "i++" en lugar de "x++".
                                 * Además está anidado dentro del bucle de
                                 * lanzamiento, lo que provoca comportamiento
                                 * incorrecto (posible bucle infinito o esperas
                                 * repetidas). Debería ser:
                                 *     for(int x = 0; x < j; x++)
                                 * pero fuera del bucle anterior. */
                                for (int x = 0; x < j; i++)
                                {
                                        int returnStatus = 0;
                                        waitpid(pid[x], &returnStatus, 0);
                                        if (returnStatus == 1)
                                        {
                                                printError();
                                        }
                                }
                        }
                }
                /* ---------- Comando único (sin "&") ---------- */
                else
                {
                        preProcess(buffer);
                }

                /* Mostrar prompt de nuevo en modo interactivo */
                if (argc == 1)
                {
                        printPrompt();
                }
        }
}

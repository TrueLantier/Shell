# Proyecto: Desarrollo de un Shell


## 1. Introducción

Un *shell* es el programa que permite a un usuario comunicarse con el sistema operativo mediante comandos. Construir uno es una de las mejores formas de aplicar los conceptos estudiados en el curso: procesos, hilos, planificación y sistema de archivos.

## 2. Objetivo general

Diseñar e implementar un shell funcional que integre los principales conceptos de un sistema operativo.

## 3. Objetivos específicos

1. Crear y gestionar procesos con llamadas al sistema (`fork`, `exec`, `wait`).
2. Utilizar hilos y mecanismos de sincronización.
3. Aplicar algoritmos de planificación de procesos.
4. Interactuar con el sistema de archivos.

## 4. Nombre y prompt

Cada equipo elegirá un nombre para su shell (por ejemplo, `elchoco-shell`). El prompt debe mostrar al menos el nombre del shell y el directorio actual:

```
elchoco-shell:/home/usuario>
```

---

## 5. Requisitos obligatorios

### A. Núcleo del shell

- Mostrar el prompt y leer una línea de comandos.
- Separar el comando y sus argumentos (separados por espacios).
- Ejecutar programas externos (por ejemplo `ls`, `cat`, `grep`) creando un proceso hijo con `fork` + `exec`, y esperar su finalización con `wait`.
- Comandos internos mínimos:

| Comando | Función |
|---------|---------|
| `cd <dir>` | Cambia el directorio actual. Sin argumentos, va al directorio personal (`HOME`). |
| `pwd` | Muestra el directorio actual. |
| `exit` | Termina el shell. |
| `help` | Muestra la lista de comandos internos con una breve descripción. |

- Manejar errores con mensajes claros (comando no encontrado, argumentos inválidos, archivo inexistente).
- Una línea vacía no debe producir error; el shell simplemente muestra el prompt de nuevo.

### B. Procesos

- **Segundo plano:** un comando terminado en `&` (por ejemplo `sleep 30 &`) se ejecuta sin que el shell espere por él. El shell muestra el prompt de inmediato.
- **Procesos zombie:** el shell debe recoger (con `waitpid`) los procesos en segundo plano que terminan, para que no queden como zombie.
- **`jobs`:** lista los procesos en segundo plano. Para cada uno muestra **número de trabajo, PID, comando y estado** (`En ejecución` o `Terminado`). Ejemplo:

  ```
  [1]  4521  sleep 30      En ejecución
  [2]  4530  ls -R /       Terminado
  ```

- **`kill <pid> [señal]`:** envía una señal al proceso indicado. Si no se indica la señal, se envía `SIGTERM`. Debe aceptar al menos `9` (`SIGKILL`) como señal opcional (por ejemplo, `kill 4521 9`).
- **`Ctrl+C`:** el shell no debe terminar al recibir esta señal. Solo debe interrumpirse el proceso que esté en ejecución en primer plano.

### C. Hilos

Implementar un comando interno que use **al menos 2 hilos** y sincronización con *mutex* o semáforos. Ejemplos válidos:

- `pcount <archivo>`: cuenta las líneas de un archivo dividiendo el trabajo entre varios hilos.
- `psum <n>`: suma los números de 1 a *n* repartidos entre hilos.

Condiciones:

- El número de hilos puede ser fijo (por ejemplo 4) o recibirse como argumento.
- Los hilos deben compartir al menos una variable (como un total acumulado) y protegerla para evitar condiciones de carrera.
- El resultado debe ser siempre el mismo, sin importar cuántas veces se ejecute.

### D. Planificación

**`sched <archivo> <algoritmo> [quantum]`** lee de un archivo una lista de procesos simulados y los planifica con uno de estos algoritmos:

- `fcfs`: primero en llegar, primero en ser atendido.
- `rr`: Round Robin. Requiere el valor del *quantum* como último argumento.

Ejemplos de uso:

```
sched procesos.txt fcfs
sched procesos.txt rr 3
```

**Formato del archivo de entrada:** una línea por proceso, con tres campos separados por espacios: `nombre tiempo_de_llegada duración`. Ejemplo:

```
P1 0 5
P2 1 3
P3 2 8
P4 3 6
```

**Salida esperada:**

- El orden de ejecución (puede mostrarse como diagrama de Gantt en texto).
- El **tiempo de espera** y el **tiempo de retorno** de cada proceso.
- Los **promedios** de ambos tiempos.

Ejemplo de salida para `fcfs`:

```
Orden: P1 -> P2 -> P3 -> P4

Proceso  Llegada  Duración  Espera  Retorno
P1       0        5         0       5
P2       1        3         4       7
P3       2        8         6       14
P4       3        6         13      19

Espera promedio:  5.75
Retorno promedio: 11.25
```

### E. Sistema de archivos

Implementar los siguientes comandos **sin llamar al programa externo equivalente**, usando llamadas al sistema o funciones de la biblioteca estándar (`opendir`, `readdir`, `stat`, `open`, `read`, `mkdir`, `unlink`, etc.):

| Comando | Función |
|---------|---------|
| `ls [dir]` | Lista el contenido del directorio indicado (o del actual). Para cada entrada muestra **nombre, tamaño y permisos**. No hace falta implementar opciones como `-l` o `-a`. |
| `mkdir <dir>` | Crea un directorio. |
| `rm <archivo>` | Elimina un archivo (no hace falta eliminar directorios). |
| `cat <archivo>` | Muestra el contenido de un archivo. |
| `stat <archivo>` | Muestra **tamaño, permisos, fecha de modificación y tipo** (archivo regular o directorio). |

Los permisos pueden mostrarse en formato `rwxr-xr-x` o en octal (`755`). Todos los comandos deben mostrar un mensaje de error claro si el archivo o directorio no existe o no hay permisos.

---

## 6. Entregables

1. **Código fuente** organizado y comentado, con un `Makefile` (o instrucciones claras) para compilar.
2. **Informe técnico** (PDF o Markdown, máximo 10 páginas) con:
   - Descripción del diseño y estructura del programa.
   - Explicación de cómo se aplicó cada concepto (procesos, hilos, planificación y sistema de archivos).
   - Manual de uso: lista de comandos y ejemplos.
   - Pruebas realizadas y resultados.
   - Dificultades encontradas y conclusiones.
   - Reparto de tareas entre los integrantes.
3. **Archivos de prueba**: al menos un archivo de ejemplo para `sched`.
4. **Demostración** presencial o en video corto (máximo 10 minutos) mostrando el funcionamiento.
5. **Defensa oral:** cada integrante debe poder explicar cualquier parte del código.

### Estructura sugerida del repositorio

```
elchoco-shell/
├── src/            # código fuente
├── tests/          # archivos y scripts de prueba
├── docs/           # informe y manual
├── Makefile
└── README.md
```

---

## 7. Reglas y restricciones

- Está **prohibido** implementar un comando interno llamando a `system()` o a otro shell (por ejemplo `system("ls")`).
- Se permite consultar documentación (`man`, libros, tutoriales), pero el código debe ser **propio**.
- Todo código tomado de una fuente externa debe citarse y limitarse a lo estrictamente necesario.
- Debe compilar y ejecutarse sin errores graves. Se recomienda evitar fugas de memoria (revisar con `valgrind`).
- El trabajo debe subirse a un repositorio con historial de *commits* de todos los integrantes.

---

## 8. Recursos recomendados

- Páginas del manual: `man 2 fork`, `man 2 execve`, `man 2 waitpid`, `man 2 kill`, `man 2 sigaction`, `man 7 signal`, `man 3 pthread_create`, `man 3 pthread_mutex_lock`, `man 3 opendir`, `man 3 readdir`, `man 2 stat`, `man 2 open`, `man 2 getcwd`.
- Libro de texto de la asignatura (capítulos de procesos, hilos, planificación y sistema de archivos).
- *Stephen Brennan: "Tutorial - Write a Shell in C"* (referencia introductoria).

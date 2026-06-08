#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_LINE 1024
char *search_path[MAX_LINE];
int path_count = 0;

// Único mensaje de error permitido en todo el proyecto (UdeA Requisito 2.7)
void print_error() {
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message)); 
}

// Función encargada de procesar y ejecutar un único comando (Interno o Externo)
void execute_command(char *cmd) {
    char *args[MAX_LINE];
    int arg_count = 0;
    char *redirect_file = NULL;

    // 1. Manejo y análisis estricto de Redirección (Operador '>')
    char *redir_pos = strchr(cmd, '>');
    if (redir_pos != NULL) {
        *redir_pos = '\0';
        char *file_part = redir_pos + 1;
        
        // Extraer el archivo de destino limpiando espacios en blanco
        redirect_file = strtok(file_part, " \t\r\n");
        // ERROR: Si hay múltiples archivos o ninguno a la derecha del operador '>'
        if (strtok(NULL, " \t\r\n") != NULL || redirect_file == NULL) {
            print_error();
            return;
        }
    }

    // 2. Tokenización avanzada: división del comando por espacios y tabulaciones
    char *token = strtok(cmd, " \t\r\n");
    while (token != NULL) {
        args[arg_count++] = token;
        token = strtok(NULL, " \t\r\n");
    }
    args[arg_count] = NULL;

    if (arg_count == 0) return; // Línea vacía o con solo espacios

    // 3. Implementación de Comandos Integrados (Built-in Commands)
    if (strcmp(args[0], "exit") == 0) {
        if (arg_count != 1) { print_error(); return; } // exit no acepta argumentos
        exit(0);
    } 
    else if (strcmp(args[0], "cd") == 0) {
        if (arg_count != 2) { print_error(); return; } // cd requiere exactamente 1 argumento
        if (chdir(args[1]) != 0) { print_error(); }
        return;
    } 
    else if (strcmp(args[0], "path") == 0) {
        path_count = 0; // Se limpia la estructura de rutas previa
        for (int i = 1; i < arg_count; i++) {
            search_path[path_count++] = strdup(args[i]);
        }
        return;
    }

    // 4. Búsqueda secuencial en el Search Path del Shell usando access()
    char executable_path[MAX_LINE];
    int found = 0;

    for (int i = 0; i < path_count; i++) {
        snprintf(executable_path, sizeof(executable_path), "%s/%s", search_path[i], args[0]);
        if (access(executable_path, X_OK) == 0) { // Comprobación de existencia y permisos de ejecución
            found = 1;
            break;
        }
    }

    if (!found) {
        print_error();
        return;
    }

    // 5. Creación Dinámica de Procesos (Fork & Execv)
    pid_t pid = fork();
    if (pid == 0) { // Contexto del Proceso Hijo
        if (redirect_file != NULL) {
            // Reorientación dual de STDOUT y STDERR hacia el archivo físico 
            int fd = open(redirect_file, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd < 0) { print_error(); exit(1); }
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            close(fd);
        }
        execv(executable_path, args);
        print_error(); // Si execv retorna, la llamada al sistema falló
        exit(1);
    } else if (pid < 0) {
        print_error();
    }
}

int main(int argc, char *argv[]) {
    FILE *input = stdin;

    // Inicialización obligatoria del PATH por defecto (/bin)
    search_path[path_count++] = strdup("/bin");

    // Validación de argumentos de arranque del Shell (Máximo 1 archivo para modo Batch)
    if (argc > 2) { print_error(); exit(1); }

    // Activación del Modo Batch (Lectura desde un script de comandos)
    if (argc == 2) {
        input = fopen(argv[1], "r");
        if (input == NULL) { print_error(); exit(1); }
    }

    char *line = NULL;
    size_t linecap = 0;
    ssize_t linelen;

    // Bucle Principal de Control (Loop Interactivo/Batch)
    while (1) {
        if (argc == 1) { // Imprimir prompt únicamente en modo interactivo
            printf("wish> ");
            fflush(stdout);
        }

        if ((linelen = getline(&line, &linecap, input)) == -1) break; // Fin de archivo (EOF)

        // 6. Segmentación de Comandos Paralelos (Operador '&')
        char *commands[MAX_LINE];
        int cmd_count = 0;
        
        char *cmd_token = strtok(line, "&");
        while (cmd_token != NULL) {
            commands[cmd_count++] = cmd_token;
            cmd_token = strtok(NULL, "&");
        }

        // Lanzamiento concurrente y asíncrono de los comandos
        for (int i = 0; i < cmd_count; i++) {
            execute_command(commands[i]);
        }

        // Sincronización obligatoria: Esperar a que TODOS los hijos terminen (Evita procesos zombies)
        while (wait(NULL) > 0);
    }

    free(line);
    if (argc == 2) fclose(input);
    return 0;
}
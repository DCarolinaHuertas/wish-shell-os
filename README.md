# Práctica No. 2: API de Procesos - Wisconsin Shell (wish)
**Asignatura:** Laboratorio de Sistemas Operativos  
**Institución:** Universidad de Antioquia - Departamento de Ingeniería de Sistemas

## 1. Integrantes del Grupo
* **Nombre Completo 1:** [DIANA CAROLINA HUERTAS GONZALEZ] - **Correo:** [diana.huertas@udea.edu.co] - **C.C:** [40944999] 

---

## 2. Documentación de Funciones Desarrolladas
El diseño de la aplicación se fragmentó de manera modular para aislar las llamadas al sistema críticas:

* **`void print_error()`**: Centraliza la salida de fallos del sistema empleando la primitiva de bajo nivel `write()` apuntada directamente hacia el descriptor de flujo `STDERR_FILENO`[cite: 113, 114, 115]. Esto garantiza que los errores no se desvíen por tuberías o redirecciones convencionales de salida estándar.
* **`void execute_command(char *cmd)`**: Núcleo lógico del Shell[cite: 34]. Se encarga de:
  1. Detectar y desglosar caracteres de redirección (`>`)[cite: 91, 97].
  2. Parsear el comando por medio de tokens posicionales limpios de espacios redundantes[cite: 124, 125].
  3. Evaluar e interceptar comandos integrados (`exit`, `cd`, `path`)[cite: 74, 75, 77].
  4. Realizar búsquedas de rutas binarias válidas mediante `access()`[cite: 61, 63, 64].
  5.Clonar el espacio de direccionamiento con `fork()` e invocar `execv()`[cite: 48, 49].
* **`int main(int argc, char *argv[])`**: Administrador del ciclo de vida general del programa[cite: 38]. [cite_start]Inicializa las variables de entorno base (`/bin`) [cite: 68][cite_start], discrimina el comportamiento del software entre Modo Interactivo y Modo Batch [cite: 29, 30][cite_start], procesa cadenas paralelas con el delimitador `&` [cite: 103] [cite_start]y realiza barreras de sincronización pasiva controlando la recolección de subprocesos mediante `wait()`[cite: 109].

---

## 3. Problemas Presentados y Soluciones Técnicas
Durante el desarrollo de la práctica se afrontaron los siguientes retos de diseño:

1. **Problema con Entornos de Redirección Cruzada:** Al ejecutar comandos con `>` se perdían los flujos de diagnóstico o no se truncaban los archivos previos.  
   * **Solución:** Se implementó una duplicación dual utilizando `dup2(fd, STDOUT_FILENO)` y `dup2(fd, STDERR_FILENO)`, forzando al sistema operativo a fusionar ambos canales dentro del archivo destino de manera limpia[cite: 95, 96].
2. **Generación de Procesos Huérfanos/Zombies en comandos Paralelos:** Al lanzar múltiples operaciones concurrentes con `&`, el prompt retornaba antes de que concluyeran las tareas en segundo plano[cite: 105].  
   * **Solución:** Se incrustó un bucle de recolección bloqueante `while (wait(NULL) > 0);` inmediatamente después del despacho de la ráfaga, deteniendo el hilo de ejecución principal del Shell hasta el cese total de los subprocesos[cite: 109, 110].

---

## 4. Pruebas de Funcionalidad Exitosas
Se validaron los requerimientos del sistema mediante los siguientes escenarios[cite: 216]:
* **Prueba Interactiva:** Ejecución fluida de `ls -la`, filtrando directorios de manera dinámica[cite: 29, 36].
* **Prueba de Errores Robustos:** Verificación de parámetros truncados (`cd` sin argumentos o `exit` con argumentos extras) arrojando controladamente la cadena estandarizada `An error has occurred`[cite: 82, 83, 112].
* **Prueba de Redirección:** Operación exitosa de `ls /bin > log.txt` generando la persistencia y sobreescritura del archivo físico en disco de forma correcta[cite: 93, 94, 96].

---

## 5. Manifiesto de Transparencia de IA Generativa
* **Apoyo Tecnológico:** Se utilizó inteligencia artificial generativa exclusivamente para acelerar la resolución de errores en el despliegue del subsistema Linux en Windows (WSL2), diagnosticar fallos en bucles de llamadas `wait()`, y estructurar el formato estándar de documentación técnica bajo Markdown. Toda la lógica conceptual de llamadas POSIX se derivó y contrastó directamente de la documentación de diseño provista en la guía de la práctica.
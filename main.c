#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "fs.h"

#define LINE_MAX 1024

// Quitar saltos de linea
static void trim_newline(char *s)
{
    if (!s)
        return;
    size_t len = strlen(s);
    if (len > 0 && s[len - 1] == '\n')
    {
        s[len - 1] = '\0';
    }
}

// Si el texto empieza y termina con comillas dobles, las quita.
static void strip_quotes(char *s)
{
    if (!s)
        return;
    size_t len = strlen(s);
    if (len >= 2 && s[0] == '"' && s[len - 1] == '"')
    {
        // mover todo un carácter a la izquierda y cortar al final
        memmove(s, s + 1, len - 2);
        s[len - 2] = '\0';
    }
}

static void print_help(void)
{
    printf("Comandos disponibles:\n");
    printf("  CREATE <nombre> <tamano_bytes>\n");
    printf("  WRITE  <nombre> <offset> <texto>\n");
    printf("  READ   <nombre> <offset> <tamano>\n");
    printf("  DELETE <nombre>\n");
    printf("  LIST\n");
    printf("  HELP\n");
    printf("  EXIT\n");
}

int main(void)
{
    char line[LINE_MAX];

    fs_init();
    printf("Sistema de archivos.\n");
    print_help();

    while (1)
    {
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }

        trim_newline(line);

        // ignorar líneas vacías
        if (line[0] == '\0')
        {
            continue;
        }

        // detectar comando principal
        char cmd[16];
        if (sscanf(line, "%15s", cmd) != 1)
        {
            printf("No se pudo leer el comando.\n");
            continue;
        }

        // CREATE <nombre> <tamano_bytes>
        if (strcmp(cmd, "CREATE") == 0)
        {
            char name[MAX_FILE_NAME];
            int size;

            if (sscanf(line, "CREATE %63s %d", name, &size) != 2)
            {
                printf("Uso: CREATE <nombre> <tamano_bytes>\n");
                continue;
            }

            int r = fs_create(name, size);
            if (r == FS_OK)
            {
                printf("Archivo '%s' creado con tamano %d bytes.\n", name, size);
            }
            else if (r == FS_ERR_TOO_MANY_FILES)
            {
                printf("Error: no hay espacio en la tabla de archivos.\n");
            }
            else if (r == FS_ERR_NO_SPACE)
            {
                printf("Error: no hay bloques suficientes para ese tamano.\n");
            }
            else if (r == FS_ERR_INVALID_ARG)
            {
                printf("Error: argumentos invalidos o archivo ya existe.\n");
            }
            else
            {
                printf("Error inesperado: %d\n", r);
            }
        }

        // WRITE <nombre> <offset> <texto>
        // El texto puede tener espacios.
        else if (strcmp(cmd, "WRITE") == 0)
        {
            char name[MAX_FILE_NAME];
            int offset;
            char data[LINE_MAX];

            // %[^\n] lee "todo lo que no sea salto de linea" = el resto de la línea
            int n = sscanf(line, "WRITE %63s %d %[^\n]", name, &offset, data);
            if (n < 3)
            {
                printf("Uso: WRITE <nombre> <offset> <texto>\n");
                continue;
            }

            // S el texto viene entre comillas, se las quitamos
            strip_quotes(data);

            int data_len = (int)strlen(data);
            int r = fs_write(name, offset, data, data_len);
            if (r >= 0)
            {
                printf("Se escribieron %d bytes en '%s'.\n", r, name);
            }
            else if (r == FS_ERR_NOT_FOUND)
            {
                printf("Error: archivo no encontrado.\n");
            }
            else if (r == FS_ERR_OUT_OF_BOUNDS)
            {
                printf("Error: escritura fuera del tamano del archivo.\n");
            }
            else if (r == FS_ERR_INVALID_ARG)
            {
                printf("Error: argumentos invalidos.\n");
            }
            else
            {
                printf("Error inesperado: %d\n", r);
            }
        }

        // READ <nombre> <offset> <tamano>
        else if (strcmp(cmd, "READ") == 0)
        {
            char name[MAX_FILE_NAME];
            int offset;
            int size;

            if (sscanf(line, "READ %63s %d %d", name, &offset, &size) != 3)
            {
                printf("Uso: READ <nombre> <offset> <tamano>\n");
                continue;
            }

            if (size <= 0)
            {
                printf("El tamano a leer debe ser positivo.\n");
                continue;
            }

            char *buffer = (char *)malloc((size_t)size + 1);
            if (!buffer)
            {
                printf("Error: no se pudo reservar memoria para la lectura.\n");
                continue;
            }

            int r = fs_read(name, offset, size, buffer);
            if (r >= 0)
            {
                buffer[r] = '\0'; /* lo tratamos como string */
                printf("Salida: \"%s\"\n", buffer);
            }
            else if (r == FS_ERR_NOT_FOUND)
            {
                printf("Error: archivo no encontrado.\n");
            }
            else if (r == FS_ERR_OUT_OF_BOUNDS)
            {
                printf("Error: lectura fuera del archivo.\n");
            }
            else if (r == FS_ERR_INVALID_ARG)
            {
                printf("Error: argumentos invalidos.\n");
            }
            else
            {
                printf("Error inesperado: %d\n", r);
            }

            free(buffer);
        }

        // DELETE <nombre>
        else if (strcmp(cmd, "DELETE") == 0)
        {
            char name[MAX_FILE_NAME];

            if (sscanf(line, "DELETE %63s", name) != 1)
            {
                printf("Uso: DELETE <nombre>\n");
                continue;
            }

            int r = fs_delete(name);
            if (r == FS_OK)
            {
                printf("Archivo '%s' eliminado.\n", name);
            }
            else if (r == FS_ERR_NOT_FOUND)
            {
                printf("Error: archivo no encontrado.\n");
            }
            else
            {
                printf("Error inesperado: %d\n", r);
            }
        }

        // LIST
        else if (strcmp(cmd, "LIST") == 0)
        {
            fs_list();
        }

        // HELP
        else if (strcmp(cmd, "HELP") == 0)
        {
            print_help();
        }

        // EXIT
        else if (strcmp(cmd, "EXIT") == 0 || strcmp(cmd, "QUIT") == 0)
        {
            printf("Saliendo.\n");
            break;
        }

        // Comando desconocido
        else
        {
            printf("Comando desconocido: '%s'. Escriba HELP para ayuda.\n", cmd);
        }
    }

    return 0;
}

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "fs.h"
#include "parser.h"

/* Quita el salto de línea final si existe */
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

/* Elimina comentarios que comienzan con '#'.
   Todo lo que esté desde '#' hasta el final de la línea se descarta. */
static void strip_comment(char *s)
{
    if (!s)
        return;
    char *p = strchr(s, '#');
    if (p)
    {
        *p = '\0';
    }
}

/* Elimina espacios en blanco al inicio y al final de la cadena. */
static void trim_spaces(char *s)
{
    if (!s)
        return;

    /* trim inicio */
    char *start = s;
    while (*start == ' ' || *start == '\t' || *start == '\r')
    {
        start++;
    }

    if (*start == '\0')
    {
        s[0] = '\0';
        return;
    }

    /* trim final */
    char *end = start + strlen(start) - 1;
    while (end > start && (*end == ' ' || *end == '\t' || *end == '\r'))
    {
        *end = '\0';
        end--;
    }

    if (start != s)
    {
        memmove(s, start, strlen(start) + 1);
    }
}

/* Si el texto empieza y termina con comillas dobles, las quita.
   Ejemplo:  "Hola mundo"  ->  Hola mundo */
static void strip_quotes(char *s)
{
    if (!s)
        return;
    size_t len = strlen(s);
    if (len >= 2 && s[0] == '"' && s[len - 1] == '"')
    {
        memmove(s, s + 1, len - 2);
        s[len - 2] = '\0';
    }
}

/* Procesa UNA línea de comando.
   No hace bucles ni lee archivos, eso se hace afuera. */
int parser_process_line(const char *input_line)
{
    if (!input_line)
    {
        return 1;
    }

    char line[PARSER_LINE_MAX];

    /* Copiamos la línea a un buffer modificable */
    strncpy(line, input_line, PARSER_LINE_MAX - 1);
    line[PARSER_LINE_MAX - 1] = '\0';

    /* Limpiar salto de línea, comentarios y espacios */
    trim_newline(line);
    strip_comment(line);
    trim_spaces(line);

    /* Ignorar líneas vacías (o que eran solo comentarios) */
    if (line[0] == '\0')
    {
        return 1;
    }

    /* Detectar comando principal */
    char cmd[16];
    if (sscanf(line, "%15s", cmd) != 1)
    {
        printf("No se pudo leer el comando.\n");
        return 1;
    }

    /* ==== CREATE <nombre> <tamano_bytes> ==== */
    if (strcmp(cmd, "CREATE") == 0)
    {
        char name[MAX_FILE_NAME];
        int size;

        if (sscanf(line, "CREATE %63s %d", name, &size) != 2)
        {
            printf("Uso: CREATE <nombre> <tamano_bytes>\n");
            return 1;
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

        return 1;
    }

    /* ==== WRITE <nombre> <offset> <texto> ==== */
    if (strcmp(cmd, "WRITE") == 0)
    {
        char name[MAX_FILE_NAME];
        int offset;
        char data[PARSER_LINE_MAX];

        int n = sscanf(line, "WRITE %63s %d %[^\n]", name, &offset, data);
        if (n < 3)
        {
            printf("Uso: WRITE <nombre> <offset> <texto>\n");
            return 1;
        }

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

        return 1;
    }

    /* ==== READ <nombre> <offset> <tamano> ==== */
    if (strcmp(cmd, "READ") == 0)
    {
        char name[MAX_FILE_NAME];
        int offset;
        int size;

        if (sscanf(line, "READ %63s %d %d", name, &offset, &size) != 3)
        {
            printf("Uso: READ <nombre> <offset> <tamano>\n");
            return 1;
        }

        if (size <= 0)
        {
            printf("El tamano a leer debe ser positivo.\n");
            return 1;
        }

        char *buffer = (char *)malloc((size_t)size + 1);
        if (!buffer)
        {
            printf("Error: no se pudo reservar memoria para la lectura.\n");
            return 1;
        }

        int r = fs_read(name, offset, size, buffer);
        if (r >= 0)
        {
            buffer[r] = '\0';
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
        return 1;
    }

    /* ==== DELETE <nombre> ==== */
    if (strcmp(cmd, "DELETE") == 0)
    {
        char name[MAX_FILE_NAME];

        if (sscanf(line, "DELETE %63s", name) != 1)
        {
            printf("Uso: DELETE <nombre>\n");
            return 1;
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

        return 1;
    }

    /* ==== LIST ==== */
    if (strcmp(cmd, "LIST") == 0)
    {
        fs_list();
        return 1;
    }

    /* ==== EXIT / QUIT ==== */
    if (strcmp(cmd, "EXIT") == 0 || strcmp(cmd, "QUIT") == 0)
    {
        printf("Saliendo.\n");
        return 0; /* indica que se debe terminar */
    }

    printf("Comando desconocido: '%s'.\n", cmd);
    return 1;
}
int parser_run_script(const char *filename)
{
    if (!filename)
    {
        return FS_ERR_INVALID_ARG;
    }

    FILE *f = fopen(filename, "r");
    if (!f)
    {
        perror("No se pudo abrir el archivo de script");
        return FS_ERR_INVALID_ARG;
    }

    char line[PARSER_LINE_MAX];
    int keep_running = 1;

    while (keep_running && fgets(line, sizeof(line), f) != NULL)
    {
        keep_running = parser_process_line(line);
    }

    fclose(f);
    return FS_OK;
}

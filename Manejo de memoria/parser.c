#include "parser.h"
#include "memory.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void process_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) {
        perror("Error abriendo archivo de entrada");
        exit(EXIT_FAILURE);
    }

    char line[256];
    int line_no = 0;

    while (fgets(line, sizeof(line), f)) {
        line_no++;

        // quitar salto de línea
        line[strcspn(line, "\r\n")] = '\0';

        // saltar espacios iniciales
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;

        // líneas vacías
        if (*p == '\0') continue;

        // comentarios
        if (*p == '#') continue;

        char cmd[16];
        if (sscanf(p, "%15s", cmd) != 1) {
            continue;
        }

        if (strcmp(cmd, "ALLOC") == 0) {
            char name[32];
            size_t size;
            if (sscanf(p, "%*s %31s %zu", name, &size) != 2) {
                fprintf(stderr, "Error de sintaxis ALLOC en línea %d: '%s'\n",
                        line_no, line);
                continue;
            }
            mem_alloc(name, size);

        } else if (strcmp(cmd, "REALLOC") == 0) {
            char name[32];
            size_t size;
            if (sscanf(p, "%*s %31s %zu", name, &size) != 2) {
                fprintf(stderr, "Error de sintaxis REALLOC en línea %d: '%s'\n",
                        line_no, line);
                continue;
            }
            mem_realloc(name, size);

        } else if (strcmp(cmd, "FREE") == 0) {
            char name[32];
            if (sscanf(p, "%*s %31s", name) != 1) {
                fprintf(stderr, "Error de sintaxis FREE en línea %d: '%s'\n",
                        line_no, line);
                continue;
            }
            mem_free(name);

        } else if (strcmp(cmd, "PRINT") == 0) {
            mem_print();

        } else {
            fprintf(stderr, "Comando desconocido en línea %d: '%s'\n", line_no, cmd);
        }
    }

    fclose(f);
}

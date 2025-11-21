#include <stdio.h>
#include "fs.h"
#include "parser.h"

int main(void)
{
    fs_init();

    printf("Ejecutando pruebas desde input.txt\n");
    int r = parser_run_script("input.txt");
    if (r != FS_OK)
    {
        printf("Error al ejecutar el script: %d\n", r);
    }

    return 0;
}

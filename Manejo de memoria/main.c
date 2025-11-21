#include <stdio.h>
#include <stdlib.h>

#include "memory.h"
#include "parser.h"

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr,
                "Uso: %s <archivo_entrada> <tam_pool_bytes> <estrategia>\n"
                "  estrategia: first | best | worst\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    const char *file_path = argv[1];
    size_t pool_size = (size_t)strtoull(argv[2], NULL, 10);
    if (pool_size == 0) {
        fprintf(stderr, "Error: tamaño de pool inválido '%s'\n", argv[2]);
        return EXIT_FAILURE;
    }

    Strategy strat = mem_parse_strategy(argv[3]);

    mem_init(pool_size, strat);

    printf("Simulador de memoria: pool=%zu bytes, estrategia=%s\n",
           pool_size, mem_strategy_name(strat));

    process_file(file_path);

    /* PRINT final opcional para ver cómo queda al final */
    mem_print();

    mem_destroy();
    return EXIT_SUCCESS;
}

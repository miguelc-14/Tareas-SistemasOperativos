#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>

typedef enum {
    STRAT_FIRST,
    STRAT_BEST,
    STRAT_WORST
} Strategy;

/* Inicialización / destrucción del pool */
void mem_init(size_t pool_size, Strategy strat);
void mem_destroy(void);

/* Operaciones de alto nivel */
int  mem_alloc(const char *name, size_t size);
int  mem_free(const char *name);
int  mem_realloc(const char *name, size_t new_size);
void mem_print(void);

/* Helpers para estrategia */
Strategy   mem_parse_strategy(const char *s);
const char *mem_strategy_name(Strategy s);

#endif

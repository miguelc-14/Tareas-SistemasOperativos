#include "memory.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_NAME_LEN 32

typedef struct Block {
    size_t start;               // offset dentro del pool
    size_t size;                // tamaño del bloque
    int    free;                // 1 = libre, 0 = ocupado
    char   name[MAX_NAME_LEN];  // nombre de la variable si está ocupado
    struct Block *next;
} Block;

/* --------- estado global del simulador --------- */

static char    *g_pool      = NULL;
static size_t   g_pool_size = 0;
static Block   *g_head      = NULL;
static Strategy g_strategy  = STRAT_FIRST;

/* --------- helpers privados (static) --------- */

static Block *find_block_by_name(const char *name) {
    Block *cur = g_head;
    while (cur) {
        if (!cur->free && strcmp(cur->name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

static Block *find_free_block(size_t size) {
    Block *cur   = g_head;
    Block *best  = NULL;
    Block *worst = NULL;

    switch (g_strategy) {
    case STRAT_FIRST:
        while (cur) {
            if (cur->free && cur->size >= size) {
                return cur; // primer ajuste
            }
            cur = cur->next;
        }
        return NULL;

    case STRAT_BEST:
        while (cur) {
            if (cur->free && cur->size >= size) {
                if (!best || cur->size < best->size) {
                    best = cur;
                }
            }
            cur = cur->next;
        }
        return best;

    case STRAT_WORST:
        while (cur) {
            if (cur->free && cur->size >= size) {
                if (!worst || cur->size > worst->size) {
                    worst = cur;
                }
            }
            cur = cur->next;
        }
        return worst;
    }

    return NULL;
}

static void fill_block(Block *b, const char *name) {
    size_t len = strlen(name);
    if (len == 0) return;

    char *base = g_pool + b->start;
    for (size_t i = 0; i < b->size; ++i) {
        base[i] = name[i % len];
    }
}

static void coalesce_free(void) {
    Block *cur = g_head;
    while (cur && cur->next) {
        if (cur->free && cur->next->free) {
            Block *to_remove = cur->next;
            cur->size += to_remove->size;
            cur->next = to_remove->next;
            free(to_remove);
        } else {
            cur = cur->next;
        }
    }
}

static Block *alloc_block_raw(size_t size, const char *name) {
    Block *b = find_free_block(size);
    if (!b) {
        return NULL;
    }

    if (b->size == size) {
        b->free = 0;
        strncpy(b->name, name, MAX_NAME_LEN - 1);
        b->name[MAX_NAME_LEN - 1] = '\0';
        fill_block(b, name);
        return b;
    } else {
        Block *free_block = (Block *)malloc(sizeof(Block));
        if (!free_block) {
            fprintf(stderr, "Error: no se pudo crear bloque libre en split\n");
            return NULL;
        }

        free_block->start = b->start + size;
        free_block->size  = b->size - size;
        free_block->free  = 1;
        free_block->name[0] = '\0';
        free_block->next  = b->next;

        b->size = size;
        b->free = 0;
        strncpy(b->name, name, MAX_NAME_LEN - 1);
        b->name[MAX_NAME_LEN - 1] = '\0';
        b->next = free_block;

        fill_block(b, name);
        return b;
    }
}

/* --------- API pública --------- */

void mem_init(size_t size, Strategy strat) {
    g_pool = (char *)calloc(size, 1);
    if (!g_pool) {
        fprintf(stderr, "Error: no se pudo reservar el pool de memoria\n");
        exit(EXIT_FAILURE);
    }

    g_pool_size = size;
    g_strategy  = strat;

    g_head = (Block *)malloc(sizeof(Block));
    if (!g_head) {
        fprintf(stderr, "Error: no se pudo crear el bloque inicial\n");
        free(g_pool);
        exit(EXIT_FAILURE);
    }

    g_head->start = 0;
    g_head->size  = size;
    g_head->free  = 1;
    g_head->name[0] = '\0';
    g_head->next  = NULL;
}

void mem_destroy(void) {
    Block *cur = g_head;
    while (cur) {
        Block *next = cur->next;
        free(cur);
        cur = next;
    }
    g_head = NULL;

    free(g_pool);
    g_pool = NULL;
    g_pool_size = 0;
}

int mem_alloc(const char *name, size_t size) {
    if (find_block_by_name(name)) {
        fprintf(stderr, "Error: variable '%s' ya existe\n", name);
        return 0;
    }

    Block *b = alloc_block_raw(size, name);
    if (!b) {
        fprintf(stderr, "Error: no hay bloque libre suficiente para ALLOC %s %zu\n",
                name, size);
        return 0;
    }

    printf("ALLOC %s %zu -> OK (offset=%zu)\n", name, size, b->start);
    return 1;
}

int mem_free(const char *name) {
    Block *b = find_block_by_name(name);
    if (!b) {
        fprintf(stderr, "Error: FREE variable '%s' no existe\n", name);
        return 0;
    }
    if (b->free) {
        fprintf(stderr, "Advertencia: FREE sobre bloque ya libre '%s'\n", name);
        return 0;
    }

    b->free = 1;
    b->name[0] = '\0';
    // opcional: memset(g_pool + b->start, 0, b->size);

    coalesce_free();
    printf("FREE %s -> OK\n", name);
    return 1;
}

int mem_realloc(const char *name, size_t new_size) {
    Block *b = find_block_by_name(name);
    if (!b) {
        fprintf(stderr, "Error: REALLOC variable '%s' no existe\n", name);
        return 0;
    }

    if (new_size == b->size) {
        fill_block(b, name);
        printf("REALLOC %s %zu -> sin cambio\n", name, new_size);
        return 1;
    }

    if (new_size < b->size) {
        size_t diff = b->size - new_size;
        if (diff > 0) {
            Block *free_block = (Block *)malloc(sizeof(Block));
            if (!free_block) {
                fprintf(stderr, "Error: no se pudo crear bloque libre en REALLOC shrink\n");
                return 0;
            }

            free_block->start = b->start + new_size;
            free_block->size  = diff;
            free_block->free  = 1;
            free_block->name[0] = '\0';
            free_block->next  = b->next;

            b->size = new_size;
            b->next = free_block;

            coalesce_free();
        }
        fill_block(b, name);
        printf("REALLOC %s %zu -> reducido\n", name, new_size);
        return 1;
    }

    /* new_size > b->size: intentar expandir in-place */
    size_t extra = new_size - b->size;

    if (b->next && b->next->free && b->next->size >= extra) {
        Block *n = b->next;
        if (n->size == extra) {
            b->size += n->size;
            b->next = n->next;
            free(n);
        } else {
            n->start += extra;
            n->size  -= extra;
            b->size   = new_size;
        }
        fill_block(b, name);
        printf("REALLOC %s %zu -> expandido in-place\n", name, new_size);
        return 1;
    }

    /* no se puede in-place: nuevo bloque */
    Block *new_block = alloc_block_raw(new_size, name);
    if (!new_block) {
        fprintf(stderr, "Error: REALLOC %s %zu -> no hay espacio para nuevo bloque\n",
                name, new_size);
        return 0;
    }

    fill_block(new_block, name);
    b->free = 1;
    b->name[0] = '\0';
    coalesce_free();

    printf("REALLOC %s %zu -> movido a offset=%zu\n",
           name, new_size, new_block->start);
    return 1;
}

void mem_print(void) {
    printf("\n===== ESTADO ACTUAL DE LA MEMORIA =====\n");
    Block *cur = g_head;
    size_t total_free = 0;
    size_t total_used = 0;
    int    free_blocks = 0;
    int    used_blocks = 0;

    int i = 0;
    while (cur) {
        printf("Bloque %d: offset=%6zu  size=%6zu  %s",
               i, cur->start, cur->size, cur->free ? "LIBRE " : "OCUPADO");

        if (!cur->free) {
            printf("  var=%s", cur->name);
            total_used += cur->size;
            used_blocks++;
        } else {
            total_free += cur->size;
            free_blocks++;
        }
        printf("\n");

        cur = cur->next;
        i++;
    }

    printf("---------------------------------------\n");
    printf("Total usado : %zu bytes en %d bloques\n", total_used, used_blocks);
    printf("Total libre : %zu bytes en %d bloques\n", total_free, free_blocks);
    printf("Fragmentos libres (huecos): %d\n", free_blocks);
    printf("=======================================\n\n");
}

Strategy mem_parse_strategy(const char *s) {
    if (strcmp(s, "first") == 0 || strcmp(s, "first-fit") == 0) {
        return STRAT_FIRST;
    } else if (strcmp(s, "best") == 0 || strcmp(s, "best-fit") == 0) {
        return STRAT_BEST;
    } else if (strcmp(s, "worst") == 0 || strcmp(s, "worst-fit") == 0) {
        return STRAT_WORST;
    } else {
        fprintf(stderr,
                "Estrategia '%s' desconocida, usando first-fit por defecto\n",
                s);
        return STRAT_FIRST;
    }
}

const char *mem_strategy_name(Strategy s) {
    switch (s) {
    case STRAT_FIRST: return "first-fit";
    case STRAT_BEST:  return "best-fit";
    case STRAT_WORST: return "worst-fit";
    default:          return "unknown";
    }
}

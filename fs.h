#ifndef FS_H
#define FS_H

#include <stddef.h>
#define BLOCK_SIZE 512    /* tamaño de cada bloque en bytes */
#define TOTAL_BLOCKS 2048 /* 2048 * 512 = 1 MB simulado      */

#define MAX_FILES 100       /* máximo de archivos en el directorio */
#define MAX_FILE_NAME 64    /* largo máximo del nombre de archivo  */
#define MAX_FILE_BLOCKS 256 /* bloques máximos que puede usar un archivo */

// Retornos
#define FS_OK 0                  /* operación exitosa */
#define FS_ERR_NO_SPACE -1       /* no hay bloques suficientes */
#define FS_ERR_NOT_FOUND -2      /* archivo no existe */
#define FS_ERR_INVALID_ARG -3    /* argumentos inválidos (offset, tamaño, etc.) */
#define FS_ERR_TOO_MANY_FILES -4 /* no hay espacio en la tabla de archivos */
#define FS_ERR_OUT_OF_BOUNDS -5  /* se intenta leer/escribir fuera del archivo */

// Estructura de una entrada en la tabla de archivos
typedef struct
{
    char name[MAX_FILE_NAME];    /* nombre del archivo                  */
    int size;                    /* tamaño del archivo en bytes         */
    int blocks[MAX_FILE_BLOCKS]; /* índices de los bloques asignados    */
    int block_count;             /* cuántos de entries en blocks[] valen */
    int used;                    /* 1 si la entrada está ocupada, 0 si libre */
} FileEntry;

void fs_init(void);

int fs_create(const char *name, int size);

// Escribe datos en un archivo existente.
int fs_write(const char *name, int offset, const char *data, int data_len);

// Lee datos de un archivo existente.
int fs_read(const char *name, int offset, int size, char *buffer);

// Elimina datos
int fs_delete(const char *name);

/* Lista todos los archivos en el sistema de archivos.
   Imprime por stdout (con printf) el nombre y el tamaño. */
void fs_list(void);

#endif /* FS_H */

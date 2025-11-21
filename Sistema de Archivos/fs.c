#include <stdio.h>
#include <string.h>
#include "fs.h"

static unsigned char storage[TOTAL_BLOCKS][BLOCK_SIZE];
static int block_used[TOTAL_BLOCKS];

static FileEntry directory[MAX_FILES];

static int find_file_index(const char *name)
{
    if (name == NULL)
    {
        return -1;
    }

    for (int i = 0; i < MAX_FILES; i++)
    {
        if (directory[i].used && strcmp(directory[i].name, name) == 0)
        {
            return i;
        }
    }
    return -1;
}

static int find_free_directory_slot(void)
{
    for (int i = 0; i < MAX_FILES; i++)
    {
        if (!directory[i].used)
        {
            return i;
        }
    }
    return -1;
}

static int allocate_blocks(int *out_blocks, int needed)
{
    int count = 0;

    for (int i = 0; i < TOTAL_BLOCKS && count < needed; i++)
    {
        if (!block_used[i])
        {
            block_used[i] = 1;     /* marcar como ocupado */
            out_blocks[count] = i; /* guardar índice */
            count++;
        }
    }

    if (count < needed)
    {
        /* No hubo suficientes bloques, revertimos los que habíamos tomado */
        for (int j = 0; j < count; j++)
        {
            int b = out_blocks[j];
            if (b >= 0 && b < TOTAL_BLOCKS)
            {
                block_used[b] = 0;
            }
        }
        return FS_ERR_NO_SPACE;
    }

    return FS_OK;
}

/* Libera todos los bloques de un archivo */
static void free_blocks_of_file(FileEntry *f)
{
    if (f == NULL)
        return;

    for (int i = 0; i < f->block_count; i++)
    {
        int b = f->blocks[i];
        if (b >= 0 && b < TOTAL_BLOCKS)
        {
            block_used[b] = 0;
        }
    }
}

void fs_init(void)
{
    /* limpiar tabla de bloques */
    for (int i = 0; i < TOTAL_BLOCKS; i++)
    {
        block_used[i] = 0;
    }

    /* limpiar directorio */
    for (int i = 0; i < MAX_FILES; i++)
    {
        directory[i].used = 0;
        directory[i].size = 0;
        directory[i].block_count = 0;
        directory[i].name[0] = '\0';
    }

    /*Limpiar el storage */
    for (int i = 0; i < TOTAL_BLOCKS; i++)
    {
        memset(storage[i], 0, BLOCK_SIZE);
    }
}

int fs_create(const char *name, int size)
{
    if (name == NULL || size < 0)
    {
        return FS_ERR_INVALID_ARG;
    }

    /* evitar nombres vacíos o demasiado largos */
    if (name[0] == '\0' || strlen(name) >= MAX_FILE_NAME)
    {
        return FS_ERR_INVALID_ARG;
    }

    /* verificar que el archivo no exista ya */
    if (find_file_index(name) != -1)
    {

        return FS_ERR_INVALID_ARG;
    }

    /* buscar espacio en el directorio */
    int dir_index = find_free_directory_slot();
    if (dir_index == -1)
    {
        return FS_ERR_TOO_MANY_FILES;
    }

    /* calcular bloques necesarios para 'size' bytes */
    int blocks_needed = 0;
    if (size > 0)
    {
        blocks_needed = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
    }

    if (blocks_needed > MAX_FILE_BLOCKS)
    {
        /* El archivo se pasó */
        return FS_ERR_NO_SPACE;
    }

    int status = FS_OK;
    int tmp_blocks[MAX_FILE_BLOCKS];

    if (blocks_needed > 0)
    {
        status = allocate_blocks(tmp_blocks, blocks_needed);
        if (status != FS_OK)
        {
            return status; /* seguramente FS_ERR_NO_SPACE */
        }
    }

    /* llenar la entrada del directorio */
    FileEntry *f = &directory[dir_index];
    f->used = 1;
    strncpy(f->name, name, MAX_FILE_NAME - 1);
    f->name[MAX_FILE_NAME - 1] = '\0';
    f->size = size;
    f->block_count = blocks_needed;

    for (int i = 0; i < blocks_needed; i++)
    {
        f->blocks[i] = tmp_blocks[i];
    }

    return FS_OK;
}

int fs_write(const char *name, int offset, const char *data, int data_len)
{
    if (name == NULL || data == NULL || data_len < 0 || offset < 0)
    {
        return FS_ERR_INVALID_ARG;
    }

    int idx = find_file_index(name);
    if (idx == -1)
    {
        return FS_ERR_NOT_FOUND;
    }

    FileEntry *f = &directory[idx];

    /* verificar que no se salga del tamaño del archivo */
    if (offset + data_len > f->size)
    {
        return FS_ERR_OUT_OF_BOUNDS;
    }

    /* Si el archivo tiene tamaño 0, no hay bloques asignados
       y no deberíamos escribir nada. */
    if (f->size == 0 || f->block_count == 0)
    {
        if (data_len == 0)
        {
            return 0; /* nada que escribir */
        }
        return FS_ERR_OUT_OF_BOUNDS;
    }

    for (int i = 0; i < data_len; i++)
    {
        int pos = offset + i;             /* posición dentro del archivo */
        int block_idx = pos / BLOCK_SIZE; /* índice dentro de f->blocks[] */
        int in_block = pos % BLOCK_SIZE;  /* desplazamiento dentro del bloque */

        if (block_idx < 0 || block_idx >= f->block_count)
        {

            return FS_ERR_OUT_OF_BOUNDS;
        }

        int phys_block = f->blocks[block_idx];
        storage[phys_block][in_block] = (unsigned char)data[i];
    }

    return data_len; /* bytes escritos */
}

int fs_read(const char *name, int offset, int size, char *buffer)
{
    if (name == NULL || buffer == NULL || size < 0 || offset < 0)
    {
        return FS_ERR_INVALID_ARG;
    }

    int idx = find_file_index(name);
    if (idx == -1)
    {
        return FS_ERR_NOT_FOUND;
    }

    FileEntry *f = &directory[idx];

    if (offset >= f->size)
    {
        /* no hay nada que leer desde esa posición */
        return FS_ERR_OUT_OF_BOUNDS;
    }

    /* No podemos leer más allá del final del archivo */
    int max_can_read = f->size - offset;
    int to_read = size;
    if (to_read > max_can_read)
    {
        to_read = max_can_read;
    }

    if (to_read == 0)
    {
        return 0; /* nada que leer */
    }

    if (f->size == 0 || f->block_count == 0)
    {
        return 0;
    }

    for (int i = 0; i < to_read; i++)
    {
        int pos = offset + i;
        int block_idx = pos / BLOCK_SIZE;
        int in_block = pos % BLOCK_SIZE;

        if (block_idx < 0 || block_idx >= f->block_count)
        {
            /* otra vez, en teoría no debería pasar si to_read está bien calculado */
            return FS_ERR_OUT_OF_BOUNDS;
        }

        int phys_block = f->blocks[block_idx];
        buffer[i] = (char)storage[phys_block][in_block];
    }

    return to_read; /* bytes leídos */
}

int fs_delete(const char *name)
{
    if (name == NULL)
    {
        return FS_ERR_INVALID_ARG;
    }

    int idx = find_file_index(name);
    if (idx == -1)
    {
        return FS_ERR_NOT_FOUND;
    }

    FileEntry *f = &directory[idx];

    /* liberar bloques en block_used[] */
    free_blocks_of_file(f);

    /* limpiar la entrada del directorio */
    f->used = 0;
    f->size = 0;
    f->block_count = 0;
    f->name[0] = '\0';

    return FS_OK;
}

void fs_list(void)
{
    int count = 0;

    for (int i = 0; i < MAX_FILES; i++)
    {
        if (directory[i].used)
        {
            printf("%s - %d bytes\n", directory[i].name, directory[i].size);
            count++;
        }
    }

    if (count == 0)
    {
        printf("(no hay archivos)\n");
    }
}

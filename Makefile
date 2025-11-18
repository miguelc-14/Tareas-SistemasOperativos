# Nombre del ejecutable
TARGET = fs

# Archivos fuente
SRCS = main.c fs.c

# Compilador y banderas
CC = gcc
CFLAGS = -Wall -Wextra -std=c11

# Regla por defecto: compilar todo
all: $(TARGET)

# Cómo construir el ejecutable a partir de los .c
$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

# Borrar archivos generados
clean:
	rm -f $(TARGET)

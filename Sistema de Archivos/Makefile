# Compilador y banderas
CC     = gcc
CFLAGS = -Wall -Wextra -std=c11

# Ejecutables
TARGET_FS   = fs
TARGET_TEST = test

# Objetos
OBJS_FS     = main.o fs.o
OBJS_TEST   = test.o parser.o fs.o

# Regla por defecto: compilar ambos ejecutables
all: $(TARGET_FS) $(TARGET_TEST)

# fs
$(TARGET_FS): $(OBJS_FS)
	$(CC) $(CFLAGS) $(OBJS_FS) -o $(TARGET_FS)

# test
$(TARGET_TEST): $(OBJS_TEST)
	$(CC) $(CFLAGS) $(OBJS_TEST) -o $(TARGET_TEST)


main.o: main.c fs.h
	$(CC) $(CFLAGS) -c main.c

fs.o: fs.c fs.h
	$(CC) $(CFLAGS) -c fs.c

parser.o: parser.c parser.h fs.h
	$(CC) $(CFLAGS) -c parser.c

test.o: test.c fs.h parser.h
	$(CC) $(CFLAGS) -c test.c


clean:
	rm -f *.o $(TARGET_FS) $(TARGET_TEST)

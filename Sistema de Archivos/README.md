# Sistema de Archivos Simple

Trabajo corto para el curso Principios de Sistemas Operativos. Implementa un sistema de archivos muy básico en C usando memoria simulada.

## Archivos del proyecto

- `fs.h`: Header con constantes, estructuras y prototipos del sistema de archivos.
- `fs.c`: Implementación del sistema de archivos (bloques, directorio, create, read, write, delete, list).
- `main.c`: Programa principal con el intérprete de comandos.
- `Makefile` (opcional): Para compilar fácilmente con `make`.
- `Dockerfile` (opcional): Para compilar y ejecutar dentro de un contenedor Docker.

## Compilación

### Opción 1: GCC

```bash
gcc main.c fs.c -o fs
```

### Opción 2: Make

```bash
make
```

Esto generará el ejecutable `fs`.

## Ejecución

```bash
./fs
```

En Windows:

```bash
.\fs.exe
```

### Con Docker

1. Construir la imagen:

```bash
docker build -t tc04 .
```

2. Ejecutar el programa:

```bash
docker run -it --rm tc04
```

## Comandos soportados

**CREATE `<nombre>` `<tamano_bytes>`**  
Crea un archivo con el tamaño indicado.

**WRITE `<nombre>` `<offset>` `<texto>`**  
Escribe el texto a partir de un offset.  
Ejemplo:

```text
WRITE arch1.txt 0 "Hola Mundo"
```

**READ `<nombre>` `<offset>` `<tamano>`**  
Lee hasta `<tamano>` bytes desde el offset.

**DELETE `<nombre>`**  
Elimina el archivo y libera los bloques asociados.

**LIST**  
Muestra todos los archivos y sus tamaños.

**HELP**  
Muestra la ayuda.

**EXIT**  
Termina el programa.

## Notas

- El sistema usa un arreglo de bloques como almacenamiento simulado.
- Se limitan la cantidad máxima de archivos y el tamaño total de almacenamiento.
- Todo se mantiene en memoria; al finalizar el programa se pierde la información.

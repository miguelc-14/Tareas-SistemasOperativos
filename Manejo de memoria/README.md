# Simulador de Manejo de Memoria (PSO TC3)

Simulador escrito en C para la tarea de **Manejo de Memoria**.  
Modela un *heap* simple sobre un arreglo fijo de bytes y permite probar tres algoritmos de asignación:

- **First-fit**
- **Best-fit**
- **Worst-fit**

Las operaciones soportadas en el archivo de entrada (`input.txt`) son:

- `ALLOC nombre tamaño`
- `FREE nombre`
- `REALLOC nombre nuevo_tamaño`
- `PRINT`

El simulador muestra **fragmentación externa**, una **fuga de memoria** y varios casos de **manejo de errores**.

---

## Enalce al video

- **Video:** https://youtu.be/G8F0ZD9Kq5k


## 1. Requisitos

- Docker
- Docker Compose

*(Opcional sin Docker: gcc estándar, C11)*

---

## 2. Estructura del proyecto

Archivos principales:

- `main.c`  
  Punto de entrada. Parseo de argumentos y llamado al parser + manejador de memoria.

- `memory.c` / `memory.h`  
  Lógica del “heap”:
  - pool de memoria,
  - lista de bloques (offset, size, libre/ocupado, nombre),
  - implementación de `mem_alloc`, `mem_free`, `mem_realloc`, `mem_print`,
  - estrategias **first-fit**, **best-fit**, **worst-fit**.

- `parser.c` / `parser.h`  
  Lee el archivo de entrada, interpreta:
  - `ALLOC`, `FREE`, `REALLOC`, `PRINT`
  - y llama a las funciones de `memory.c`.

- `input.txt`  
  Archivo de pruebas que:
  - genera **fragmentación**,
  - simula una **fuga de memoria** (`LEAK`),
  - prueba **errores** (free/realoc de variables inexistentes, doble free, nombres duplicados, falta de espacio).

- `run.sh`  
  Script de entrada para Docker. Llama al binario así:

  ```sh
  ./memsim input.txt 1024 <estrategia>
  ```

- `Dockerfile` / `docker-compose.yml`  
  Para compilar y ejecutar todo dentro de un contenedor.

---

## 3. Construcción con Docker

Desde la carpeta del proyecto:

```bash
docker compose build
# o para forzar recompilación
docker compose build --no-cache
```

Esto:

- Compila `main.c`, `memory.c`, `parser.c` en un binario `memsim`.
- Copia `input.txt` y `run.sh` dentro de la imagen.
- Deja el `ENTRYPOINT` apuntando a `./run.sh`.

---

## 4. Ejecución con Docker (first, best, worst)

El script `run.sh` espera **una estrategia** como parámetro:

```sh
./run.sh first|best|worst
```

Desde Docker Compose lo usamos así:

```bash
# First-fit
docker compose run --rm memsim first

# Best-fit
docker compose run --rm memsim best

# Worst-fit
docker compose run --rm memsim worst
```

Internamente, cada comando ejecuta:

```sh
./memsim input.txt 1024 <estrategia>
```

donde:

- `input.txt` = archivo de pruebas de la tarea,
- `1024` = tamaño del pool de memoria en bytes,
- `<estrategia>` = `first`, `best` o `worst`.

---

## 5. Descripción de la tarea (lo que hace el programa)

La tarea consiste en simular un **gestor de memoria dinámica** sobre un pool fijo de bytes:

- Reservamos un **pool** (por ejemplo 1024 bytes).
- Encima mantenemos una lista enlazada de **bloques** con:
  - `offset` (inicio dentro del pool),
  - `size` (tamaño en bytes),
  - estado: **LIBRE** / **OCUPADO**,
  - nombre lógico de la “variable” (`A`, `B`, `C`, `LEAK`, etc.).
- Implementamos:
  - `ALLOC`: busca un hueco libre según el algoritmo (first/best/worst),
  - `FREE`: marca el bloque como libre y hace **coalescing** con vecinos libres,
  - `REALLOC`: intenta crecer o reducir:
    - si reduce → parte el bloque y deja el sobrante como libre,
    - si crece → intenta expandir in-place con el bloque libre siguiente;
      si no puede, reserva un bloque nuevo y “mueve” la variable,
  - `PRINT`: muestra el estado actual de los bloques y el total de memoria usada/libre.

---

## 6. Qué prueba `input.txt`

`input.txt` está diseñado para mostrar:

### 6.1 Fragmentación + `REALLOC`

- Se reservan varios bloques (`A`, `B`, `C`, `D`).
- Se libera un bloque intermedio (`B`) para crear un **hueco**.
- Se usan varios `REALLOC` para:
  - agrandar `A` usando parte del hueco,
  - reducir `C` y generar bloques libres pequeños,
  - agrandar `D`, que a veces obliga a mover el bloque a otra posición.

Se hace `PRINT` **antes y después de cada `FREE` y `REALLOC`**  
para poder ver cómo se parte y se fusiona la memoria.

### 6.2 Fuga de memoria

- Se hace `ALLOC LEAK 150` y **nunca se libera**.
- Se reserva y libera una variable temporal (`TMP1`).

En los `PRINT` posteriores, `LEAK` sigue apareciendo como **OCUPADO**, mostrando la **fuga de memoria**.

### 6.3 Manejo de errores

Se prueban los siguientes casos:

- `FREE` de variable inexistente (`FREE UNKNOWN`).
- `REALLOC` de variable inexistente.
- `ALLOC` con nombre duplicado (`ALLOC A` cuando `A` ya existe).
- **Doble free** (`FREE DF` dos veces).
- `REALLOC` de un bloque ya liberado (`REALLOC DF` después de liberarlo).
- `ALLOC` de un bloque demasiado grande (`BIG 3000` > pool).

En cada caso se imprimen mensajes de error, y los `PRINT` antes y después permiten verificar que el estado de los bloques **no cambia** cuando la operación es inválida.

---

## 7. Comparación de algoritmos

Ejecutando el mismo `input.txt` con:

```bash
docker compose run --rm memsim first
docker compose run --rm memsim best
docker compose run --rm memsim worst
```

se puede comparar:

- **First-fit**  
  Usa el **primer hueco libre** suficientemente grande.

- **Best-fit**  
  Usa el **hueco libre más pequeño** que alcance.

- **Worst-fit**  
  Usa el **hueco libre más grande** disponible.

Los `PRINT` muestran cómo:

- los mismos bloques (`A`, `C`, `D`, `LEAK`) pueden terminar en **offsets distintos** según la estrategia,
- la **fragmentación externa** cambia (tamaños y posiciones de los bloques libres),
- algunos `REALLOC` logran crecer in-place en ciertos algoritmos y en otros obligan a mover el bloque.

---

## 8. Compilación sin Docker (opcional)

Si se quiere probar directamente con gcc:

```bash
gcc -Wall -Wextra -O2 -std=c11 -o memsim main.c memory.c parser.c

# Ejecutar con alguna estrategia:
./memsim input.txt 1024 first
./memsim input.txt 1024 best
./memsim input.txt 1024 worst
```

---



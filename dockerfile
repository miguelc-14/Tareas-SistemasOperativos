FROM gcc:latest

WORKDIR /app
COPY . /app

# Compilar el proyecto usando el Makefile
RUN make

# Ejecutable del makefil
CMD ["./fs"]

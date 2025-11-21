FROM gcc:latest

WORKDIR /app

# Código + archivo de pruebas + script
COPY main.c memory.c parser.c memory.h parser.h input.txt run.sh ./

RUN gcc -Wall -Wextra -O2 -std=c11 \
    -o memsim \
    main.c memory.c parser.c

RUN chmod +x run.sh

# No hay CMD, solo ENTRYPOINT
ENTRYPOINT ["./run.sh"]

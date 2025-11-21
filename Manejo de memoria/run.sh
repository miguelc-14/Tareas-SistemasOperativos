#!/bin/sh
set -e

if [ $# -lt 1 ]; then
    echo "Uso: memsim <estrategia>"
    echo "  estrategia: first | best | worst"
    exit 1
fi

ALG="$1"              # first, best o worst
INPUT="input.txt"
POOL=1024

echo "Ejecutando memsim con archivo=${INPUT}, pool=${POOL}, estrategia=${ALG}"
echo

./memsim "$INPUT" "$POOL" "$ALG"

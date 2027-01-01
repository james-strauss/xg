#!/bin/sh
# build32.sh - build libXG (32-bit) against the Clean3D reconstruction.
# Objects + libXG.so land in src/build/. Headers for cl.h/clu.h/clio.h/
# clut.h are taken from $CLINC (default ~/working/clean/include).
set -e
CLINC="${CLINC:-$HOME/working/clean/include}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/src/build"
cd "$ROOT/src"
for f in *.c; do
    gcc -m32 -std=c99 -fPIC -fno-common -Wall -Wno-format \
        -Wno-error=incompatible-pointer-types \
        -Wno-error=int-conversion \
        -Wno-error=implicit-function-declaration \
        -I../include -I"$CLINC" -DNDEBUG \
        -o "build/${f%.c}.o" -c "$f"
done
gcc -m32 -shared -o build/libXG.so build/*.o
echo "built: $ROOT/src/build/libXG.so"

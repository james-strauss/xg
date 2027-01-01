#!/bin/sh
# build_demos32.sh - build all demos (32-bit) against src/build/libXG.so.
# Prereq: tools/build32.sh has been run. Binaries land in src/build/demos/.
set -e
CL="${CL:-$HOME/working/clean}"
P="$CL/external/prefix/usr/lib/i386-linux-gnu"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/src/build/demos"
for d in "$ROOT"/demos/*.c; do
    n=$(basename "$d" .c)
    gcc -m32 -w \
        -Wno-error=incompatible-pointer-types \
        -Wno-error=int-conversion \
        -Wno-error=implicit-function-declaration \
        -I"$ROOT/include" -I"$CL/include" "$d" \
        -o "$ROOT/src/build/demos/$n" \
        -L"$ROOT/src/build" -L"$CL/lib" -L"$P" \
        -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
        -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
        -Wl,-rpath,"$ROOT/src/build" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"
done
echo "built: $(ls "$ROOT/src/build/demos" | wc -l) demos"

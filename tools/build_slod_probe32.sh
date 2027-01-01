#!/bin/sh
# build_slod_probe32.sh - build the Batch 2 (A2) SLOD refinement probe.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CL="${CL:-$HOME/working/clean}"
P="$CL/external/prefix/usr/lib/i386-linux-gnu"
gcc -m32 -w \
    -Wno-error=incompatible-pointer-types \
    -Wno-error=implicit-function-declaration \
    -I"$ROOT/include" -I"$CL/include" "$ROOT/doc/probes/xg_slod_probe.c" \
    -o "$ROOT/src/build/xg_slod_probe" \
    -L"$ROOT/src/build" -L"$CL/lib" -L"$P" \
    -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
    -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
    -Wl,-rpath,"$ROOT/src/build" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"

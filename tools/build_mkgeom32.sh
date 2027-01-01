#!/bin/sh
# build_mkgeom32.sh - build tools/mkgeom (32-bit), then generate the
# richer closed demo models into data/ (gitignored).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CL="${CL:-$HOME/working/clean}"
P="$CL/external/prefix/usr/lib/i386-linux-gnu"
mkdir -p "$ROOT/data"
gcc -m32 -w \
    -Wno-error=incompatible-pointer-types \
    -Wno-error=implicit-function-declaration \
    -I"$ROOT/include" -I"$CL/include" "$ROOT/tools/mkgeom.c" \
    -o "$ROOT/src/build/mkgeom" \
    -L"$ROOT/src/build" -L"$CL/lib" -L"$P" \
    -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
    -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
    -Wl,-rpath,"$ROOT/src/build" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"
gcc -m32 -w \
    -Wno-error=incompatible-pointer-types \
    -Wno-error=implicit-function-declaration \
    -I"$ROOT/include" -I"$CL/include" "$ROOT/tools/silcount.c" \
    -o "$ROOT/src/build/silcount" \
    -L"$ROOT/src/build" -L"$CL/lib" -L"$P" \
    -lXG -lCLUT -lCLIO -lCLU -lCL -lglut -lGLU -lGL -ljpeg -lpng16 -lm \
    -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
    -Wl,-rpath,"$ROOT/src/build" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"

"$ROOT/src/build/mkgeom" torus   "$ROOT/data/torus.xgm"
"$ROOT/src/build/mkgeom" wrinkle "$ROOT/data/wrinkle.xgm" 2>/dev/null >/dev/null
"$ROOT/src/build/mkgeom" torus "$ROOT/data/torus.xgm" 2>/dev/null >/dev/null

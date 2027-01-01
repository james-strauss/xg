#!/bin/sh
# build_asan_slod_probe.sh - rebuild libXG + the SLOD refine probe
# with 32-bit AddressSanitizer and run the probe. Requires the i386 ASAN
# runtime from the Clean3D external prefix (or system gcc-multilib asan).
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CL="${CL:-$HOME/working/clean}"
A="$CL/external/prefix/usr/lib32"
P="$CL/external/prefix/usr/lib/i386-linux-gnu"
CLINC="$CL/include"
OUT=/tmp/xgasan
MODEL="${1:-$ROOT/data/rle.xgm}"

mkdir -p "$OUT"
cd "$ROOT/src"
for f in *.c; do
    gcc -m32 -std=c99 -fPIC -g -O1 -fsanitize=address -w \
        -Wno-error=incompatible-pointer-types \
        -Wno-error=int-conversion \
        -Wno-error=implicit-function-declaration \
        -I../include -I"$CLINC" -DNDEBUG \
        -o "$OUT/${f%.c}.o" -c "$f"
done
gcc -m32 -shared -fsanitize=address -o "$OUT/libXG.so" "$OUT"/*.o

gcc -m32 -g -fsanitize=address -w \
    -Wno-error=incompatible-pointer-types \
    -Wno-error=implicit-function-declaration \
    -I"$ROOT/include" -I"$CLINC" "$ROOT/doc/probes/xg_slod_probe.c" \
    -o /tmp/xgslod_asan \
    -L"$OUT" -L"$CL/lib" -L"$P" -lXG -lCLIO -lCLU -lCL -lpng16 -lm \
    -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
    -Wl,-rpath,"$OUT" -Wl,-rpath,"$A" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"

echo "  -> running under ASAN (detect_leaks off: other subsystems leak by design, that's batch 3)"
if ASAN_OPTIONS=detect_leaks=0 /tmp/xgslod_asan "$MODEL" > /tmp/xgslod_asan.log 2>&1; then
    grep -v 'ENTRY\|EXIT' /tmp/xgslod_asan.log
    echo "  -> ASAN clean: no sanitizer errors (log: /tmp/xgslod_asan.log)"
else
    status=$?
    grep -v 'ENTRY\|EXIT' /tmp/xgslod_asan.log
    echo "  -> ASAN exit $status: INVESTIGATE (log: /tmp/xgslod_asan.log)"
    exit $status
fi
exit $status

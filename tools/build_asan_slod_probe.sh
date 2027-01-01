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

echo "  -> running under ASAN (memory-error pass)"
if ASAN_OPTIONS=detect_leaks=0 /tmp/xgslod_asan "$MODEL" > /tmp/xgslod_asan.log 2>&1; then
    grep -v 'ENTRY\|EXIT' /tmp/xgslod_asan.log
    echo "  -> ASAN clean: no sanitizer errors (log: /tmp/xgslod_asan.log)"
else
    status=$?
    grep -v 'ENTRY\|EXIT' /tmp/xgslod_asan.log
    echo "  -> ASAN exit $status: INVESTIGATE (log: /tmp/xgslod_asan.log)"
    exit $status
fi

# Optional second pass: LeakSanitizer (LEAKS=1).
# KNOWN EXPECTED RESIDUAL (session 21): leaks ONLY inside clCopyMesh =
# Clean3D quirk CL-18, proven faithful against the original 2007 libCL
# (see clean3d/tests/oracle_cl18_leak.c and doc/XG-REVIEW.md B3).
# Any leak frame NOT named clCopyMesh is a NEW XG leak: investigate.
if [ "${LEAKS:-0}" = "1" ]; then
    echo "  -> leak pass (detect_leaks=1)"
    if ASAN_OPTIONS=detect_leaks=1:fast_unwind_on_malloc=0:malloc_context_size=12 \
        /tmp/xgslod_asan "$MODEL" > /tmp/xgslod_leak.log 2>&1; then
        echo "  -> leak-clean: zero leaked allocations"
    else
        total=$(grep -o 'SUMMARY: AddressSanitizer: [0-9]* byte(s) leaked in [0-9]* allocation' /tmp/xgslod_leak.log || true)
        noncl=$(grep -A4 'Direct leak\|Indirect leak' /tmp/xgslod_leak.log | grep '#1' | grep -vc 'clCopyMesh' || true)
        noncl=${noncl:-0}
        if [ "$noncl" -eq 0 ]; then
            echo "  -> residual leaks are ALL Clean3D CL-18 (clCopyMesh): expected, faithful ($total)"
        else
            grep -v 'ENTRY\|EXIT' /tmp/xgslod_leak.log
            echo "  -> $noncl NON-clCopyMesh leak stack(s): NEW XG LEAK, investigate ($total)"
            exit 5
        fi
    fi
fi
exit 0

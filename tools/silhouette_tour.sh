#!/bin/sh
# silhouette_tour.sh - look at what Batch 1 (doc/FIX-PLAN.md) achieved.
# Runs the probes headlessly, then opens the live silhouette demos.
#
# Prereqs: tools/build32.sh + tools/build_demos32.sh have been run.
# Models: data/rle.xgm (open-boundary heightmap), data/tetra.xgm (closed).

set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CL="${CL:-$HOME/working/clean}"
P="$CL/external/prefix/usr/lib/i386-linux-gnu"
MODEL="${1:-$ROOT/data/rle.xgm}"

link() { # link() <src> <out>  - compile a probe against libXG
    gcc -m32 -w \
        -Wno-error=incompatible-pointer-types \
        -Wno-error=implicit-function-declaration \
        -I"$ROOT/include" -I"$CL/include" "$1" -o "$2" \
        -L"$ROOT/src/build" -L"$CL/lib" -L"$P" \
        -lXG -lCLIO -lCLU -lCL -lpng16 -lm \
        -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
        -Wl,-rpath,"$ROOT/src/build" -Wl,-rpath,"$CL/lib" -Wl,-rpath,"$P"
}

echo "=============================================================="
echo " [1/4] The dead-on-arrival silhouette API now runs end-to-end."
echo "       (review finding A1: it used to abort with"
echo "        'adding item to null list' on EVERY call)"
echo ""
echo "  -> xg_silhouette_probe: build -> refine -> get_mesh, then the"
echo "     library's silhouette is checked against a brute-force oracle."
echo "=============================================================="
link "$ROOT/doc/probes/xg_silhouette_probe.c" /tmp/sil_probe.$$
/tmp/sil_probe.$$ "$MODEL" 2>/dev/null | grep -v 'ENTRY\|EXIT'
echo

echo "=============================================================="
echo " [2/4] Same thing on a closed model (tetrahedron)."
echo "=============================================================="
/tmp/sil_probe.$$ "$ROOT/data/tetra.xgm" 2>/dev/null | grep -v 'ENTRY\|EXIT'
echo

echo "=============================================================="
echo " [3/4] AddressSanitizer (32-bit) build: zero errors expected."
echo "       (B4 per-frame leak + B5 ghost-edge OOB write are gone;"
echo "        the ASAN rebuild happens here, takes a moment)"
echo "=============================================================="
"$ROOT/tools/build_asan_silhouette_probe.sh" "$MODEL"
echo

echo "=============================================================="
echo " [4/4] LIVE DEMO - xgsilhouette with library-computed silhouettes."
echo ""
echo "       NOTE: this step deliberately uses the TETRAHEDRON, not"
echo "       the heightmap: the heightfield is nearly flat with an"
echo "       open boundary, and this demo's silhouette definition"
echo "       excludes boundary edges - the ORIGINAL binary computes"
echo "       exactly 0 silhouettes for it too (all 1081 sweep lines"
echo "       read '0 of 24066'). A closed convex solid is what the"
echo "       light-silhouette demos want."
echo ""
echo "       RED LINES on the gray surface = current silhouettes"
echo "       (computed by the shared library utility now; the demo's"
echo "        private 90-line copy is gone)."
echo ""
echo "   keys:  q         lift the light: red horizon edges appear on"
echo "                    the tetra once the light clears it (~12x)"
echo "          w/a/s/d   move the light in y/x"
echo "          e         drop the light back inside (silhouettes go"
echo "                    to zero - faithful 2007 behaviour)"
echo "          t/g/f/h/r/y   move the model"
echo "          n         full 3x360-angle light sweep"
echo "                    (watch counts stream in the terminal)"
echo "          l         toggle the light marker"
echo "          Esc       quit"
echo "=============================================================="
read _dummy
"$ROOT/src/build/demos/xgsilhouette" "$ROOT/data/tetra.xgm"

echo
echo "Optional extra: $ROOT/src/build/demos/xgmultisilhouette $ROOT/data/tetra.xgm"
echo "  (two lights; red + green silhouette ownership; press q/a to"
echo "   move the first light and watch ownership change)"
rm -f /tmp/sil_probe.$$

# XG regression probes (sessions 19-22)

Originally standalone reproductions of the proven crashes (A1, A2); now
the permanent regression harness: every fix batch added assertions and
these must stay green. Easiest via the scripts:
`sh tools/build_slod_probe32.sh` then run the binaries in
`src/build/`; ASAN/LSAN variants `tools/build_asan_silhouette_probe.sh`
and `tools/build_asan_slod_probe.sh` (with `LEAKS=1` for the leak gate);
format gate `sh tools/fmtcheck.sh`.

Build (needs libXG.so built from ~/working/xg per session 14, and /tmp/rle.xgm
from session 18, or any .xgm model):

    P=$HOME/working/clean/external/prefix/usr/lib/i386-linux-gnu
    gcc -m32 -w -I$HOME/working/clean/include -I$HOME/working/xg/include \
        doc/probes/xg_silhouette_probe.c \
        -L$HOME/working/xg/src/build -L$HOME/working/clean/lib -L$P \
        -lXG -lCLIO -lCLU -lCL -lpng16 -lm -Wl,--allow-shlib-undefined \
        -Wl,--disable-new-dtags -Wl,-rpath,$HOME/working/xg/src/build \
        -Wl,-rpath,$HOME/working/clean/lib -Wl,-rpath,$P -o /tmp/xgtest1
    (same for xg_split_probe.c -> /tmp/xgtest2)

Current expectations (post batch-1 + batch-2 fixes):
- xg_silhouette_probe: full build->refine->get_mesh, silhouette set ==
  brute-force oracle set, exit 0 (A1 was: "adding item to null list", exit 1)
- xg_slod_probe (batch-2 anchor): headless 360-angle SLOD orbit via
  xg_lod_refine + post-orbit lod/topology tests. exit 0 on ALL models
  (before the batch-2 ->first fix: aborted ~angle 1-82 with
  "Cannot split edge N : Edge is not collapsed", wrinklehi edge 675).
- xg_split_probe (rewritten batch-2): xg_lod_refine_add_detail bottom-up
  cascade with per-step frontier invariants. exit 0 + "PASS" on ALL four
  probe models (wrinklehi 2040 splits / wrinkle 443 / torus 441; the
  OPEN-BOUNDARY rle adds 0 detail but is now memory-safe and its final
  LOD passes lod+topology tests). A2 open half is CLOSED: every candidate
  split now runs through a verified-split gate in xglod.c (full snapshot,
  split, xg_topology_test, rollback on any failure), and
  xg_topology_edge_split's chained stores are bounds-guarded so a
  tangled boundary candidate is refused instead of scattering wild heap
  writes. Also fixed here: xg_list_sort() frees its argument (was being
  called on the live active_nodes list, causing a freed-header segfault),
  xg_list_highest() returned freed memory when nothing matched (now NULL),
  and xg_topology_walk_next() bounds-checks before dereference.
  xg_model_get_LOD's bottom-up #if 0 branch stays off (hardcoded
  xg_lod_remove_item(lod,3000) hack + open-boundary trees add no detail).
- Leak policy (B3, session 21): `LEAKS=1 tools/build_asan_slod_probe.sh
  <abs-model-path>` runs a second LeakSanitizer pass (probe includes full
  LOD+model teardown). EXPECTED residual: leaks ONLY inside clCopyMesh =
  Clean3D quirk CL-18, proven faithful A/B against the original 2007
  libCL (wrinklehi 18432 B / 2 allocs, rle 69632 B / 2 allocs - the
  texcoords+edgeflags drop; xgm meshes carry colours/normals so those
  don't leak there). Any leak frame NOT named clCopyMesh is a NEW XG
  leak and fails the script (exit 5).
- xg_slod_probe D9 section (session 22): xg_lod_update_active_polygons_
  all() must satisfy xg_lod_test's edge-rule invariant exactly;
  _visible() must clear exactly the split&&invisible node claims;
  _visible->_all round-trip must stay consistent. (Old code: _visible
  aborted after its first clear - a debug return; _all used a node-claim
  rule that mismatched the canonical bitmap by the drift count - the
  latent demo-'c' desync. Three "D9 ... PASS" lines expected.)
- xg_units_acos_probe (batch-4 anchor, no model needed): xg_acos
  endpoint clamping + cone units are DEGREES end-to-end
  (asin(1/4)=14.4776deg) + shadow-volume IN/OUT classification.
  "B4 PASS", exit 0.
- Debug facility: XG_TRACE=1 on any libXG program prints
  SPLIT/COLLAPSE/TEST/INS-PARENT/INS-EDGE/DEFER-CYCLE/RESET-WIPE
  operations to stderr (see src/xglod.c).

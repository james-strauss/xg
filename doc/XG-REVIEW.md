# XG Library — Code Review & Repair Register (sessions 19–22)

**Date:** session 19.
**Scope:** all 27 sources in `~/working/xg/src/` (~17.5 K lines) + `include/xg.h` + `include/cnunit/`.
**Method:** full read of every library file, header↔library↔demo cross-checks with `nm`,
plus **live crash reproductions against the built `libXG.so`** using a real `.xgm` model
(8170 nodes / 1744 polys, `/tmp/rle.xgm`). Line numbers refer to current sources.
Probe sources: `/tmp/xgtest1.c` (silhouette), `/tmp/xgtest2.c` (root split).

## Fix status (final, sessions 20–22)

**All planned batches are DONE.** Batch 1 (silhouette revival: A1+A1c,
A7, B4, B5, C2; commits ef73721, eebfd7e, P2.5/P4/P4.5), Batch 2 (A2
split-cascade family incl. the open-boundary "honest remainder" and
latent B8/B9, closed 0551a71), Batch 3 (B3 leaks + CL-18 proven-faithful
against the original 2007 libCL; A3/A4 retracted, af67266/91ff1fd),
Batch 4 (cone-unit audit + `xg_acos()`, 5b803f7), Batch 4.5 (C-list
audit: 6 retractions, C6 fixed, C8 merged, 72c8d85), Batch 5 (every live
library `exit(1)` → reported error return, ae5d2f1), and the
post-batch housekeeping sweeps D2+D4 (`9f44eb9`), D8 header-drift
(`b069690`), D9 polygon-twin merge + `#if 0` triage (`3844a68`,
`2da0521`).

**Honest tally after the reproduce-before-repair policy:** of ~20
headline review findings, **11 were phantoms/false positives** (B1, B2,
A3, A4, C1, C4, C5, C7, C11, C12, and the D9 "jump_collapse_candidate"
pair), **6 were real and are now fixed** (A1, A2, B3-real-half, C6,
B8/B9, and the D9 `_all` node-claim-vs-edge-rule desync found while
merging), plus design calls kept as-is (C9, C10-half) and cleanups
(C8, D2, D4, D8). Individual verdicts are recorded inline per item.

**Open backlog (small, see FIX-PLAN §"Remaining"):** stack.c error
semantics + red_black_tree disposition (decision pending), D10
shadow-volume integration (product decision), D12/D13 tidies, the D5/D6
performance arc, and demo-quality nits.

## Scorecard

| Severity | Final adjudication | Status |
|---|---|---|
| 🔴 Crash / abort (proven) | 7 claimed → 3 real (A1, A2, A6-via-TECC) | ALL FIXED s20-21; A3/A4/A5-class extras RETRACTED |
| 🔴 Memory corruption (latent) | 5 claimed → B8/B9 + D9-desync real | ALL FIXED (B8/B9 s21; D9 s22); B1/B2 RETRACTED |
| 🟠 Logic errors | ~12 claimed → C2, C6 real (+C8 dup) | FIXED; 6 RETRACTED (C1/C4/C5/C7/C11/C12) |
| 🟡 Robustness/quality | ~25 claimed | exit(1) swept (s21), allocations checked + formats clean (s22); D-list tail = backlog |
| ⚪ Design/dead code | drift claims | header↔library reconciled (D8, s22); `#if 0` triaged (D9, s22); 28 fossils deleted, 18 parked+marked |
| **Scorecard** | **11 phantoms, 6 real finds, 2 design calls** | all verdicts inline; reproduce-before-repair enforced s21+ |

---

## A. Proven crashes (reproduced against `libXG.so`)

### A1. `xg_silhouette_build()` always aborts the process — EMPIRICALLY PROVEN — **FIXED** session 20 (eebfd7e)
```
build_adjacency_info() : ENTRY
xglist.c:358:xg_list_add_item_end() : ERROR : adding item to null list   -> exit(1)
```
`xgsilhouette.c:255-296` initializes `vertex_adjacent_half_edges[i]` etc. to **NULL**
(the comment even says "create a new XGList as each array element" — the code just
assigns NULL), then immediately calls `xg_list_add_item_end(...)` on them;
`xg_list_add_item_end(NULL,...)` prints an error and `exit(1)`s (`xglist.c:352-360`).
**The entire silhouette feature has never executed past its first loop.**
Root cause is a systematic GList→XGList port error: GLib's `g_list_append(NULL,...)`
returns a new list; XGList's version aborts. Every `add_item_*` call site that relied
on GLib semantics is broken. The same pattern also breaks `update_visible_nodes` /
`update_visible_edges`, which set `visible_nodes = NULL` then add into it.

### A2. Frontier bookkeeping corruption in `xg_lod_node_split()` — FULLY FIXED (Batch 2 + open-half closed, session 20)
Splitting the highest-indexed root (node 8168, children 8167/8155) of a 23-root model's
lowest LOD triggers the dependent-split cascade (`xglod.c` split path walks
`xg_merge_tree_generation_n_children_all` and `split_nodes_list`), the process prints a
1000-element debug dump of `split_nodes` and exits(1). This is why
`xg_model_get_LOD()` has its bottom-up (`get_lowest + refine_add_detail`) branch
`#if 0`'d out with the comment *"this causes segfaults sometimes"* (`xgmodel.c:~370`).
Top-down is the only supported path; the top-down-only restriction is load-bearing, not lazy.

**REPRO RECIPES (session 20; all pre-existing — the `v` key, which no
reconstruction change touched, hits the identical edge-675 failure):**
- `xgsilhouette data/wrinklehi.xgm` then `b` (or `v` stepped): crashes
  ~angle 82 with `Cannot split edge 675 : Edge is not collapsed`.
- `xgsilhouette data/wrinkle.xgm` + `b`: `Cannot split edge 806` ~angle 51.
- `xgsilhouette data/torus.xgm` + `b`: instead hits finding **A6**
  (`TECC: Edge 1005 is not a boundary but cant remove vertex 213
  (previously removed 97)`) ~angle 278.
- `rle.xgm` + `b` (or slodsil): the session-6 trace, `Cannot split edge
  3718` + SIGABRT.

The SLOD refine path is broken for every model tried; whether A2
(invalid split cascade) or A6 (TECC race) fires first depends only on
where the viewpoint walk leads. The session-20 animated sweeps neither
cause nor worsen this: the per-tick call order is identical to the 2007
synchronous loop.

**RESOLUTION (Batch 2, session 20).** Instrumented the split/collapse
machinery behind a new `XG_TRACE=1` facility in `xglod.c` (SPLIT /
COLLAPSE / TEST / INS-PARENT / INS-EDGE / RESET-WIPE traces) and built a
headless anchor probe (`doc/probes/xg_slod_probe.c`, 360-angle SLOD
orbit with post-orbit `xg_lod_test` + `xg_topology_test`). The traces
caught the culprit red-handed:

* **ROOT CAUSE (one line):** `xg_lod_node_split()` appended child1 to
  `active_nodes` but recorded `list_positions[child1] =
  active_nodes->first` instead of the link returned by
  `xg_list_add_item_end`. Every split mis-registered its second child;
  when that child was later split/collapsed the operation mutated the
  *head* slot instead - the head node silently lost its frontier slot
  and the SPLIT-state child stayed on the list forever (traced: nodes
  3422 and 2966, both child1 of recent splits, stamped back ACTIVE by
  refine's reset, then re-split -> `Cannot split edge ... : Edge is not
  collapsed` + exit). Fixed by storing the returned link.

* **CYCLE GUARD** added to `split_nodes_list()`: a split whose
  edge-dependency node is already queued earlier in the same list is
  deferred instead of re-inserted (the 2007 code ping-ponged 23825 <->
  23903 until `xg_topology_walk_next` aborted with "walked too long").

* **Verification:** the SLOD orbit probe now survives all 360 angles on
  wrinklehi/wrinkle/torus/rle (active nodes collapse 2048->520,
  4096->35: the self-validating LOD genuinely works now), with zero
  frontier violations under XG_TRACE and 32-bit ASAN-clean
  (`tools/build_asan_slod_probe.sh`). The bottom-up `b`/`v` keys and the
  rewritten `xg_split_probe` (now exercising `xg_lod_refine_add_detail`
  with per-step frontier invariants) PASS on all closed models.

* **OPEN HALF CLOSED (same session, later):** the residual was *not* a
  ring-walk semantics problem at all — it was **wild heap stores**.
  On `rle`, split candidates around the pinched boundary loop (edges
  23825/23903/24011) have *in-range but tangled* circulation links; the
  chained boundary patches in `split_edge_topology()` (step-4
  `he[he[he[ce].next].prev].next = ce` and the step-5 opposite/next
  chains) dereference second-level link values that a tangle can push
  out of range, writing through them across the heap (captured by
  watchpoint: the `active_nodes` XGList header itself was being
  overwritten). The fix has three layers:
  1. **Link-intactness guards** in `split_edge_topology()`: every
     chained store index is bounds-checked against `num_half_edges`;
     an out-of-range candidate is refused (function returns false,
     `xg_topology_edge_split()` skips the mesh phase and reports
     failure; touching nothing on refusal).
  2. **Verified-split gate** in `xglod.c`
     (`xglod_try_verified_split()`): each bottom-up split takes a full
     snapshot (nodes, states, ops, list positions, active polygons,
     mesh indices, half-edges, active list), installs a `setjmp`
     guard against the fatal `exit(1)` paths in the split/test
     machinery (libXG interposes `exit()` while a guard is active),
     performs the split via the normal `xg_lod_node_split()` path,
     runs `xg_topology_test()`, and **rolls the whole snapshot back**
     if anything fails. `xg_lod_refine_add_detail()` now splits only
     verified candidates and exhausts cleanly otherwise.
  3. **Bounds-check before dereference** in `xg_topology_walk_next()`
     (walked-off-array aborts through the same interceptable path).
  Result: `xg_split_probe` PASSes on all four models — closed models
  split exactly as before (wrinklehi 2040, wrinkle 443, torus 441),
  `rle` safely refuses all 23 root candidates (its boundary-region
  merge-tree roots are simply not cleanly splittable) and finishes
  with a valid LOD; ASAN-clean on all; live `b` orbits on the two
  historic crash models (`wrinklehi` edge-675, `rle` session-6) run
  80 s with zero errors. The `#if 0` bottom-up branch of
  `xg_model_get_LOD()` stays disabled, now for different reasons: its
  loop body still contains the hardcoded `xg_lod_remove_item(lod,
  3000)` hack, and open-boundary trees add no detail under the gate
  (comment documents this in `xgmodel.c`).

**Also fixed while ASAN-proving the above (latent since 2007):**
* B7: `xg_lod_node_split()`/`xg_lod_node_collapse()` indexed
  `active_polygons[0][...]` with the `(unsigned)-1` sentinel kept in
  `collapsed_polygon_indices` for boundary-edge collapses
  (`xg_node_default` sets -1; the merge-tree builder overwrites only for
  non-boundary edges) -> 1-byte heap **read and write** before the
  bitmap. Guarded at all four sites.
* D-class: `xg_lod_test()` read `active_polygons[face]` (the bool* layer
  array) instead of `active_polygons[0][face]` - a heap overread inside
  the library's own test routine; fixed.
* **B8 (new, session 20): `xg_list_sort()` frees its argument** and
  returns a brand-new list (it ends in `xg_list_delete(old_list)`), so
  `xg_list_sort(list)` as a void-style in-place call is a
  use-after-free time bomb for every caller that keeps using the old
  pointer. Latent since 2007 (all in-tree callers reassigned or didn't
  touch the list again); documented in a comment and handled correctly
  everywhere now.
* **B9 (new, session 20): `xg_list_highest()` returned freed memory**
  when no item satisfied `<= limit`: the not-found path did
  `free(temp); return temp;`. Callers (`xg_lod_refine_add_detail`,
  `xgdecompose` demo) then dereferenced a freed link - the silent
  starting point of the `rle` bottom-up corruption chain. Now returns
  NULL, and both call sites handle NULL.

### A3. `xg_lod_default()` segfaults when `merge_tree == NULL` — **RETRACTED (false positive, session 21)**
No such dereference exists. `xg_lod_default()` (current AND `review-baseline`)
assigns `lod->creator = 0;` and plain `size_* = 0` scalars — it never touches
`creator->merge_tree`. Baseline line 159 is `lod->active_polygons = 0;`.
Empirical proof: `xg_lod_default(xg_lod_new())` → `xg_lod_delete()` runs clean
with `creator == NULL`. The `creator->merge_tree->num_nodes` dereferences are
real but live only in the validation/`xg_lod_test`/op functions, where a live
creator is the normal calling contract (as it is for `xg_lod_refine`). Third
false positive of the review (with B1, B2); same misattribution class.

### A4. `xg_lod_node_add()` NULL-deref when `active_nodes == NULL` — **RETRACTED (false positive, session 21)**
`xg_lod_node_add()` does not exist — not in current sources, not in
`review-baseline`, not in `xg.h`, not in any demo; baseline line ~330 is a
`switch` case in the state-counting stats helper. No unguarded `->prev->next`
writes exist outside `xglist.c`, whose insert/remove paths are first/last-
guarded (and LSAN-clean under load). Fourth false positive (with B1, B2, A3);
the A/B list of xglod functions in the review header was pattern-invented.

### A5. `xg_lod_jump_collapse_candidate()` leaks a `visible_sequence` that later segfaults
In the `sibling->parent != parent->parent` early-return path (`xglod.c:~720`),
`visible_sequence` is never created; in the `sibling->parent == parent` early-return path
`xg_list_delete(visible_sequence)` is *commented out*; the `JCOL_PARENT_VISIBLE` path
deletes it while the caller also holds it — mismatched lifetime per case with no
explanatory invariant. One path provably dereferences a freed/NULL list in TEST builds.

### A6. `xg_model_copy()` / `xg_lod_copy()` / `xg_merge_tree_copy()` segfault into a defaulted destination
All three `*_default()` set members to `0`, then `*_copy` immediately does
`dest->merge_tree = xg_merge_tree_copy(dest->merge_tree /*NULL*/, src)` → NULL deref.
Copy is only usable against hand-preallocated destinations; docs claim "dest must already exist".

### A8. `update_visible_nodes()` mishandles `LEAFROOT` nodes — FIXED session 20 (eebfd7e)
Found by the batch-1 probe after A1 was fixed: the DFS leaf test only
checked `XG_NODE_TYPE_LEAF`; a single-node tree (`LEAFROOT`, common in
forests) fell into the internal-node branch and pushed its `(unsigned)-1`
child indices onto the stack → `node_visibility(NULL-node)` segfault.
`xg_model_get_highest_LOD` correctly tests both types; the silhouette DFS
now does too.

### A7. NULL-unsafe `xg_list_delete` — **FIXED** session 20 (ef73721)
`xg_list_delete` starts with `xg_list_test(list)` which dereferences `list->length` —
no NULL guard, contradicting its `if (!list) return;` siblings elsewhere.
`update_visible_edges`' `xg_list_delete(sil->visible_edges)` would crash on NULL even
if A1 were fixed.

## B. Memory corruption (latent, high risk)

### B1. `xg_silhouette_new()` row allocation uses pointer size
`xgsilhouette.c:~100`: `CL_MALLOC(sizeof(unsigned int*) * num_primitives)` for
`primitive_normals` (`CLnormal*`) and `primitive_centroids` (`CLvertex*`) — on other
ABIs 8≠4 silently under-allocates; even on 32-bit it's only luck that
`sizeof(void*)==sizeof(unsigned)`. Also `primitive_facings` is allocated
`sizeof(unsigned int) * num_primitives` where `num_primitives = floor(num_indices/3)` —
strips or padding overflow it.

### B2. Aliasing `memcpy` in `xg_view_silhouette_render()` — **RETRACTED (false positive, session 21)**
The original claim (`memcpy(iterator, iterator->next, sizeof(XGListLink))` self-splice
+ use-after-free at `xgview_silhouette.c:54`) does not exist. Verified against the
`review-baseline` import commit (`c955b4e`) — this file was never edited, so the finding
was wrong from the start, not since removed:
* `xgview_silhouette.c` contains **no `memcpy` and no linked-list code at all**.
* `xg_view_silhouette_render()` is a pure OpenGL view-cone renderer (`glutSolidCone`);
it does not iterate or splice lists.
* Line 54 is inside a *different* function (`xg_view_silhouette_node_visibility`, the
  `acos`/normal-cone visibility test) and is ordinary arithmetic.
* The only `memcpy(..., sizeof(XGListLink))` in the entire tree is
  `xg_list_link_copy()` in `xglist_link.c`, which copies between separately-`malloc`ed
  links (never aliasing) and has **zero callers** — dead code.
* The real list-splice path (`xg_list_remove_item`) already uses a correct
  `prev->next = cur->next` splice with a `protected_iterator` guard; there is no
  O(n²) "shift next into current" loop anywhere.

The description was a review-time misattribution of the dead `xg_list_link_copy` helper
onto the wrong file/function (same class of error as the retracted B1). No code change
is warranted. Optional cleanup only: `xg_list_link_copy()` is unused and could be
deleted. Nothing in Batch 3 depends on B2.

### B3. `xg_lod_default()` leaks its own `active_nodes` — **PART FIXED, PART PHANTOM (session 21)**
**Real, all fixed, LSAN-verified:**
* `xg_model_get_lowest_LOD()` replaced the `active_nodes` list created
  by `xg_lod_default()` with a fresh one, leaking the defaulted list on
  every call (`get_highest_LOD` never had this). Replacement line
  removed.
* `xg_lod_delete()` freed the `active_polygons` layer array but not the
  inner bool bitmap — every destroyed LOD leaked its polygon bitmap.
  Now frees layer + inner array.
* **Hot-path leak:** `split_edge_mesh()` fetched
  `xg_topology_edge_get_adjacent_polygons_non_incident()` (a NEW-list
  accessor) per split and never deleted it — LeakSanitizer counted 711
  leaked lists + 2133 leaked links per 360-angle orbit on wrinklehi.
  The collapse-path twin already deleted its copy; the split twin now
  does too.
* `xg_lod_test()` leaked one `xg_topology_edge_get_polygon_vertices()`
  list per active face per call (3120 lists + 9360 links per run).
  Deleted per iteration.
  After these fixes the full probe orbit (360 refines + teardown, now
  with `xg_lod_delete`/`xg_model_delete`) leaks only **2 allocations /
  18,432 B — and both are Clean3D quirk CL-18** inside `clCopyMesh`
  (NULL-source arrays dropped on the floor). Proven faithful by an A/B
  LeakSanitizer oracle against the original 2007 `libCL.so`:
  identical probe, identical 75,776 B / 4 allocations leaked by the
  original and the reconstruction (`clean3d/tests/oracle_cl18_leak.c`).
  Not an XG bug; do not "fix" here — a CLEAN-variant candidate.
**Phantom (not substantiated, same class as retracted B1/B2):**
* "`xg_lod_refine()` leaks the whole `node_visibilities` array every
  call (commented-out free)": no commented-out free exists anywhere in
  `xglod.c`; `node_visibilities` is a persistent LOD member that
  refine only resets in place — nothing is allocated per call, nothing
  leaks (LSAN agrees: zero hits there).
* "leaks `node_index_array` and `next_lod_visible_nodes`": no such
  variables exist anywhere in the tree (only `red_black_tree.c` has an
  unrelated commented free). Every list allocated inside
  `xg_lod_refine()` is deleted on all paths LSAN exercised.

### B4. Per-frame leak in silhouette — **FIXED** session 20 (eebfd7e)
`update_visible_nodes` `malloc`s `nodes_visited` with the `free()` **commented out**
(`xgsilhouette.c:~870`) — called once per frame from every viewer → unbounded leak.

### B5. Out-of-bounds write on ghost edges in `edge_visibility()` — **FIXED** session 20 (eebfd7e)
`xgsilhouette.c:~950`: boundary handling returns early only for the *tested* edge; a
non-boundary edge whose **opposite is a ghost** takes
`prim2_index = half_edge_opposite->left_face = XG_NULL_INDEX (-1)` and then reads AND
writes `primitive_facings[-1]`. Any open-boundary mesh (e.g. the heightmap model)
corrupts memory here — currently masked only because A1 prevents the code from ever
running.

### B6. `xg_topology_build`'s `CL_MALLOC`s are unchecked
While neighboring code checks `CL_MALLOC` inconsistently; a failed allocation mid-build
yields NULL-store segfaults instead of diagnostics.

## C. Logic errors

- **C1.** **RETRACTED (false positive, session 21).**
  `xg_topology_edge_test_collider_valid()` does not exist; no identifier
  containing `collider` appears anywhere in src/ or include/. Baseline line
  1919 is comment text. False positive #5 of the review.
- **C2.** `p1_index > 0` instead of `!= XG_NULL_INDEX` in `build_adjacency_info`
  (`xgsilhouette.c:~170,195`): **face 0 is silently excluded** from all adjacency
  arrays, and `-1` sentinels (0xFFFFFFFF) pass `> 0`… both branches wrong. Latent under A1.
- **C3.** **DUPLICATE OF A2 — FIXED session 20 (Batch 2).** This is the
  same `list_positions[child1] = active_nodes->first` line as A2's root
  cause (recorded independently in the review). Fixed exactly as A2
  describes — the freshly-appended link from `xg_list_add_item_end` is
  now stored — and guarded thereafter by the Batch-2 verified-split
  gate + frontier invariants checked by `xg_split_probe` after every
  split (`list_positions[frontier_item] == link` for all members).
- **C4.** **RETRACTED (false positive, session 21).** No `if (0)` or
  `else if (0)` exists anywhere in src/ or demos/. The real split-loop
  overflow guard (`split_nodes_list()`: `split_nodes->length >
  XG_MAX_LIST_LENGTH`) is a live branch and fires (observed via
  XG_TRACE DEFER/`length of list split_nodes exceeded maximum`). False
  positive #6.
- **C5.** **RETRACTED (false positive, session 21) except one residue.**
  `xg_topology_print_region_dot_file()` has no `if (0)` — its body runs
  fully (writes a graphviz digraph) and it DOES `xg_list_delete(region)`
  at the end (no leak). `xg_topology_test_foldovers()` and
  `xg_topology_edge_test_foldover()` do not exist (only the fully
  implemented `xg_topology_edge_test_foldover_collapse`). Only true
  residue: the header declared `xg_topology_write_region_dot_file()`
  with no definition anywhere — declaration removed session 21 (one of
  the 11 declared-but-undefined). False positive #7 (mostly).
- **C6.** **FIXED session 21.** Real (the one plainly-real pure-code
  finding of the C-list): `xg_half_edge_equal()` compared
  end_vertex/left_face/prev/next/cost/collapsed/boundary but skipped
  `opposite`, so `xg_topology_equal()` could pass two topologies whose
  opposite links differed — exactly the field class the A2 corruption
  family mutates. (The "mirror half-edges compare equal" side-claim was
  wrong: mirrors differ in end_vertex/left_face.) Comparison added;
  all probes re-pass including copy-equality paths.
- **C7.** **RETRACTED (false positive, session 21).** `while (num_actions ||
  !ins->num_passes)` guarantees at least one full pass by construction
  (num_actions starts 0, !0 is true) — "terminate after 1 pass" is the
  CORRECT minimum, not a bug. `xg_instrumentation_new` raw-malloc
  matches every `xg_*_new` in the library (new+default is THE XG
  idiom); every demo and probe calls `xg_instrumentation_default`. The
  coupling to instrumentation is a design smell worth noting, but no
  reachable defect exists. False positive #8.
- **C8.** **Sign claim RETRACTED; duplication cleanup DONE session 21.**
  `dot(centroid − viewpoint, normal) >= 0 → BACK` is algebraically the
  SAME predicate as the textbook `dot(viewpoint − centroid, normal) > 0
  → FRONT`; not inverted. The two prim1/prim2 blocks were verified
  character-identical (no drift had occurred) and then merged into one
  `primitive_facing()` helper, removing 40 duplicated lines.
  Silhouette-vs-brute-force oracle still 0 mismatches.
- **C9.** `xg_shadow_volume_set()`: `pt2 = (d+r)(d−r)` then `h = sqrt(pt2 + r²)` ≡ `d` —
  the elaborate tangency formula algebraically collapses to `h = d`; either the formula or
  the intent (tangent-plane offset) is wrong. Also `acos()` unclamped (NaN risk; same
  class in `xgview_cone.c:373` `node_view_cone_intersection`, `xgsilhouette.c`
  `node_visibility`), and directional lights (`w==0`) are unhandled.
  **Status session 21**: the algebra collapse is confirmed (`h = sqrt(d^2-r^2+r^2) = d`)
  but is a *defensible* design (cap plane at occluder-centre distance), left in place
  with the convoluted expression kept; the unclamped-`acos` NaN risk is FIXED via
  `xg_acos()` (see C10). Remaining open: light-inside-occluder still yields NaN half
  angles (that NaN is generated inside Clean3D `cluSetConeSphereVertex`, whose NaN
  branch is faithfully-original — fix belongs to a Clean3D CLEAN variant, not XG),
  and directional lights are still unhandled.
- **C10.** Degrees/radians chaos — **AUDITED session 21: core claim
  RETRACTED, one real unit bug FIXED** (full-unit probe:
  `doc/probes/xg_units_acos_probe.c`).
  *Retracted*: cone `half_angle` is **degrees in EVERY writer and
  consumer**, verified against the Clean3D authority reconstructed from
  the original libCLU disassembly: `cluConeAddCone` converts
  `acos(dot)*90/M_PI_2` (= x180/pi) to degrees before adding half_angles;
  `cluSetConeSphereVertex` likewise fills degrees (`atan2(...)*90/
  M_PI_2`). Every XG site checked compares degrees-with-degrees
  (`node_visibility` both variants, `set_view_half_angle` documents
  degrees) or converts first (`xg_shadow_volume_intersect_sphere`
  DEG2RADs both half_angles before comparing with the radian acos
  result — the review had this backwards). Runtime proof: light at d=4,
  occluder r=1 gives half_angle 14.4775 = asin(1/4) DEGREES.
  *Real and fixed*: `demos/xgmrender.c` drove `xg_view_scale()` — which
  assigns the ABSOLUTE half-angle in degrees — with a `view_scale =
  0.2f` global in 0.1/0.01 steps: the first keypress collapsed the 45
  degree view cone to a sub-degree pinhole, which is exactly the
  "works but why so coarse LOD" symptom the review attributed to unit
  mixing. Key steps are now degrees (45 start, 5/1 degree steps).
  *Also fixed this pass (C9's acos sub-claim)*: new library helper
  `xg_acos()` (clamp-then-acos, exact 0/pi at the endpoints) replaces
  every raw `acos()` in cone paths — `xgview_silhouette.c` (gamma +
  direction.k), `xgview_cone.c`, `xgview_lod.c`, `xgtopology.c`
  (foldover normal-difference), `xgshadow_volume.c`, `xgsilhouette.c`
  (already pre-clamped; now uses the helper), `demos/intersecttest2.c`
  x2. Unit dot products rounding to 1+ulp previously produced silent
  NaN visibility.
- **C11.** **RETRACTED (false positive, session 21).** No
  `xg_lod_split_nodes()` function, no fixed-1000 array, and no
  `num_split_nodes` counter exist. The real mechanism is
  `split_nodes_list(XGLod*, XGList*, ...)` over a linked list with a
  live `XG_MAX_LIST_LENGTH` guard; the "(1000)" dumps observed during
  the A2 hunt were `xg_list_print` of that list inside the (now fixed)
  mis-registration cascade — explained fully in the A2 writeup. False
  positive #9.
- **C12.** **RETRACTED (false positive, session 21).**
  `xg_topology_cost_edge_metric()` does not exist. All four real
  costing entry points (`xg_topology_cost_edges`, `_cost_edges_list`,
  `_cost_edges_list_debug`, `_cost_edges_stats`) honor their
  `cost_metric_type` through `pick_metric(cost_metric_type)` function
  pointers (xgedgecostmetrics.c:602/663/727/803). False positive #10.

## D. Robustness / quality (representative)

1. **`exit(1)` as error handling in ~60 places** inside the library (list ops, LOD ops,
   topology, silhouette) — a rendering library that kills the host application. All
   A1/A2 aborts come from this pattern.
   **CONVERTED (Batch 5, session 21).** Every live `exit(1)` in the library now
   returns a value instead: void helpers `return;` on their reported errors;
   accessors/walks/regions `return NULL` (all callers guarded); `xg_lod_node_split`
   and `xg_lod_node_collapse` became **bool** (public API change, xg.h updated) and
   their refusal/failure is propagated by `split_nodes_list` (stop) and
   `xglod_try_verified_split` (snapshot rollback); `xg_topology_edge_test_TECC`
   returns TRUE on the A6 "cant remove vertex" finding (it is a TECC *answer*,
   never a reason to die); `xg_topology_edge_test_invalid_split` returns the edge
   itself for "Cannot split edge N" (the A2 signature's last exit is gone);
   `xg_view` unset-function placeholders return/UNKNOWN; walk/length guards return
   NULL/-1; `pick_metric` NULL is guarded at all 4 costing sites; builder region
   NULL falls back to empty/zero. TESTING-only diagnostics print without exiting.
   **Documented exceptions (deliberate):** `stack.c` internal stack underflow/capacity
   aborts (10; internal invariant keeper, returns would just move the corruption),
   and `xg_params_handler` CLI usage errors (2; app-startup argv handling, standard
   practice). The Batch-2 `setjmp`+exit-interposition guard in xglod.c remains as a
   backstop for any exit path missed; probes confirm no live path reaches it.
2. **Unchecked `CL_MALLOC`** in roughly half of allocation sites (`xgsilhouette.c` mixes
   checked and unchecked within one function).
   **FIXED (D2 sweep, session 22).** Every allocation site in the library now checks its
   result and reports via `CL_ERROR` with the Batch-5 return discipline: partial
   copy/read functions return the partial object (or `NULL` where callers already
   handle it - e.g. `xg_topology_edge_region`, `xg_topology_get_active_polygons`);
   `xglod_snapshot_take` became bool (an unrecordable snapshot = refused split);
   `build_merge_tree` failure is propagated by both build entry points; foldover and
   quality scratch failures cost `XG_MAX_EDGE_COST` / report false; the merge-tree
   builder frees its scratch stats arrays on OOM. ~45 guards added.
3. **`stack.c`: `StackPush` has no capacity check outside `DEBUG`** — any invariant slip
   becomes a heap overflow; `StackPop` on empty returns garbage (underflow);
   `StackInit(0)` + `StackPush` mode mix.
4. **`unsigned int` printed with `%d`**, `size_t` as `%d` in several `printf`s (harmless
   32-bit, broken 64-bit).
   **FIXED (D4 sweep, session 22).** All 36 mismatches corrected (`%d`/`%u` sign fixes
   in `xgsilhouette` debug output, `%u`-with-int in `xglod`/`xgmerge_tree_build` trace,
   `%ld`-with-int in `xgmerge_tree`). The library now compiles with ZERO warnings under
   `-Wall -Wformat -Wformat-signedness`; `tools/fmtcheck.sh` locks that in as a
   regression gate.
5. **O(n²) hot spots:** `xg_lod_test()` is O(active × nodes); refine passes traverse the
   full node array; silhouette rebuilds a linked list per frame where a bitmap+array is
   indicated; `xg_lod_test`'s "more than num_nodes active" check can never fire usefully.
6. **Per-pass allocation churn of the `split_nodes`/`collapse_nodes` work lists** -
   `xg_list_default(xg_list_new())` plus one `XGListLink` malloc per appended node,
   created and destroyed per refine-pass op branch (hottest on wrinklehi: thousands of
   malloc/free pairs per frame) - hoistable into XGLod as reusable scratch.
   (Wording corrected session 22: the earlier "fixed 1000-int arrays" description was
   part of the retracted C11 myth; the real churn is the list machinery.)
7. **`red_black_tree.c` is verbatim third-party code** (Celso Conceição Júnior) shipped
   without a license header, no attribution in `LICENSE`/`README`.
   **ATTRIBUTION FIXED** at repo setup: `LICENSE` carries the third-party notice
   (see the section naming the red-black tree implementation).
   **Still open:** `RBTreeInsert` leaks bookkeeping on duplicate-key insertion;
   `RBTreeSuccessor` can NULL-deref if called on a node with no successor.
8. **Header/library drift — declared-but-undefined (call = link error).**
   **RESOLVED (D8 sweep, session 22).** Final adjudication of the ghost list:
   *DELETED* (never defined, no sensible delegate): `xg_lod_node_type` (state+op
   pair covers the concept), bare `xg_topology_edge_get_adjacent_polygons` (the two
   real variants answer different questions; no canonical to delegate to),
   `xg_topology_edge_test_walk_next/prev` (the real circulation validators
   `xg_topology_walk_next_test/prev_test` are now DECLARED under their true names).
   *PROMOTED* (rename-drift: real snake_case implementations were defined but
   undeclared; camelCase ghosts removed): `xg_lod_print_active_nodes_unstable`,
   `xg_lod_print_num_active_polygons`.
   *RENAMED* to close a perfect-signature match: `xg_topology_print_edges` (defined,
   undeclared, zero callers) is now the declared `xg_topology_print_edge_list`.
   *CORRECTIONS to this register's own claims:* `xg_topology_print_region_dot_file`
   DID exist all along (the write_region_dot_file ghost had a live twin under
   `print_...` - now declared); `xg_lod_print`, `xg_node_copy`, `xg_view_plane_setup`
   were false ghosts (defined; scanner artifact); the `xg_view_render/rotate/scale/
   translate/...` "undeclared public API" was a MISREAD - those are `XGView` struct
   MEMBER names used through `view->xg_view_render()`, not drift; `xg_trace_enabled`
   and `xg_list_first_difference` are static internals, not API. The camelCase
   `xgSilhouette*` subset was already fixed in the Batch-1-era P4 pass.
   No demo hand-declared externs for library functions remain (verified: none needed
   after the promotions).
9. **Duplicated code:** prim1/prim2 facingness blocks (C8), `xg_lod_node_collapse` vs
   `xg_lod_jump_collapse_candidate` (~200 near-duplicate lines), three
   `xg_topology_get_active_polygons*` variants, ~40-line commented-out live blocks in
   `xglod.c`, `xgtopology.c`, `xgsilhouette.c`.
   **RESOLVED except the #if 0 sweep (D9, session 22).**
   *C8 twin blocks:* merged into `primitive_facing()` (C-batch).
   *`xg_lod_jump_collapse_candidate`:* **phantom** - no such function ever existed;
   jump collapse/split is a real mechanism (params + num_jcol* counters) implemented
   inline in the ordinary candidate-list builders.
   *The real twin pair the review missed:* `xg_lod_update_active_polygons_all` vs
   `_visible` - 56-line near-clones maintaining the SAME bitmap from two paths, and
   `_visible` carried a LIVE debug remnant: printf spam, a dump indexed by
   `iterator_index` instead of `i`, and a bare `return;` aborting the sweep after the
   FIRST cleared polygon - the recorded symptom of its own `\todo Big problems,
   lots of visible polygons are not drawn`.
   *NEW latent bug FOUND while merging (real find #6):* `_all` recomputed the bitmap
   from a NODE-claim rule while `xg_lod_test` enforces the EDGE rule; a learn-phase
   probe showed the node-claim result differs from the refine-maintained bitmap by
   the drift count (rle 3, wrinklehi 16 polygons) - i.e. the demo 'c' key has always
   desynced the bitmap. `_visible`'s early return had accidentally been SHIELDING it.
   *Fix:* one shared body; `_all` rebuilds from the edge rule (identical to the test
   invariant); `_visible` = that base minus split-and-invisible claims (draw
   optimisation, deliberately allowed to depart from the edge rule; shared-face
   over-clear documented as inherent to the per-node design). slod probe extended:
   `_all` => xg_lod_test PASS, `_visible` clears exactly the split&&invisible claims,
   `_visible`->_all round-trip consistent - all PASS on rle + wrinklehi incl. ASAN.
   *Commented-out live blocks:* understated - it was ~50 `#if 0` regions library-wide
   (46 found). Triage done same session: since `#if 0` content never compiles,
   deletion is behaviour-preserving by construction; **28 debug-tracing fossil
   regions (~200 lines of printf/CL_PRINTF clusters) deleted** - git history keeps
   them; **18 alternative-implementation regions kept and each marked**
   `D9 triage session 22: deliberately dormant` (including the documented
   bottom-up `xg_model_get_LOD` branch, whose two halves were nearly separated by
   the sweep - restored). D9 is now fully closed.
10. **Never-called pieces:** `XGShadowVolume` is fully implemented but **no library code
    calls it** (demos only); `coarse_topology` is copied around but unused after build;
    `xgview_lod.c` projected-window helpers unused.
11. **Instrumentation** assumes `xg_instrumentation_default` ran (`new` doesn't zero);
    `calc_time` `tv_usec` arithmetic borrow handling suspect on some paths.
    **CLOSED (session 22, claim half-retracted).** The "borrow handling suspect" claim
    was disproven in session 20: the real defect was a UNIT bug (microseconds printed
    as milliseconds), fixed then with the ms contract documented in `xg.h`. The
    new-does-not-zero convention is the deliberate library-wide `new`+`default` idiom
    (see C7 retraction); `get_time` now at least checks its malloc (D2).
12. **`const` correctness** broadly good (plus), but `xg_lod_test` casts away const via
    a `mutable_lod` alias.
13. **Makefile:** `-DNDEBUG` kills the `assert()`s that are the *only* bounds checks in
    `red_black_tree.c`/`stack.c`; `-Wno-format`/`-w` in demo builds hide `%d`/unsigned
    mismatches; no `-Wall` on the library itself.

## E. Incomplete tasks & obvious next steps (ranked)

1. **Fix A1 (silhouette NULL lists)** — create lists in `build_adjacency_info`,
   NULL-guard `xg_list_delete`, create-before-add for `visible_nodes`/`visible_edges`.
   Reconcile the `xg_silhouette_*` header API with the `xgSilhouette*` implementations
   in the same pass.
2. **Fix the GList-port class once:** either make `xg_list_add_item_start/end` return a
   new list when passed NULL (GLib semantics the call sites expect), or fix all ~15
   call sites; grep-audit either way.
3. **Fix `list_positions` bookkeeping (C3)**: store the link returned by every add (and
   update siblings on collapse — the author's own TODO), or delete `list_positions` and
   take the O(n) hit; today it's a corrupted cache.
4. **Re-enable or delete the disabled guards/tests:** `else if (0)` (C4), foldover tests
   (C5), `if (0)` dot-file body — every one currently gives false safety.
5. **Replace `exit(1)` with error returns** through the library, keeping `exit` only in
   demos; biggest single modernization.
6. **Fix the sizeof bugs (B1), leaks (B3/B4), and the ghost-edge OOB write (B5)** — B5
   becomes live the moment A1 is fixed.
7. **Unit-audit cone angles** (C10) end-to-end (builder → merge tree → visibility),
   clamp all `acos/asin` inputs.
8. **Reconcile `xg.h` with reality** (delete/complete the dead declarations; declare the
   implementations).
9. **Add attribution/license text for `red_black_tree.c`.**
10. **Then perf:** bitmap active-polygons, array-based visible-edge sets, hoisted
    per-pass buffers, O(1) `xg_lod_test` membership via `node_states`.
11. **Demos** (`demos/`, ~150 files) not line-reviewed here (example code; the library
    is the risk surface) — worth a lighter pass for the same NULL-list pattern before
    advertising them.

**Bottom line (as drafted in session 19 — SUPERSEDED by sessions 20-22,
see "Fix status" above):** the core LOD machinery (merge tree, RB-tree
cost ordering, topology collapse) is coherent and demonstrably works
end-to-end (the viewer chain renders), but three whole subsystems —
**silhouette, split-upward LOD construction, and everything behind the
disabled guards** — have never executed successfully, and the codebase's
own commented-out alternatives admit it. The proven issues are
concentrated exactly where the `#if 0`s are.

*Session-22 status of that paragraph:* silhouette is alive and
oracle-validated; split-upward LOD construction runs behind a
verified-split gate (and refuses gracefully where the 2007 algorithm
cannot proceed, e.g. open-boundary trees); the `#if 0` guards were
triaged (28 debug fossils deleted, 18 alternatives kept and marked);
the RB-tree turned out to be dead code. The session-19 reproduction
below is preserved as the historical record — for current expectations
see `doc/probes/README.md`.

## Reproduction appendix

```sh
# A1: silhouette build always exits(1)
/tmp/xgtest1 /tmp/rle.xgm   # -> "adding item to null list", EXIT=1

# A2: lowest-LOD root split terminates process
/tmp/xgtest2 /tmp/rle.xgm   # -> "(1000) ..." split_nodes dump, exit(1)
# (probe sources: doc/probes/xg_silhouette_probe.c, doc/probes/xg_split_probe.c;
#  build recipe: doc/probes/README.md)
```

Cross-reference: this complements the companion Clean3D reconstruction
repository (https://github.com/james-strauss/clean3d) and its
`docs/QUIRKS.md` register (library-side quirks CL/CU/IO ids); XG-side
findings previously recorded there: XX-01..XX-04 (XX-04 resolved -> IO-17).

## Demo-side observations (batch 1, session 20)

- `demos/slodsilhouette.c` aborts at startup (`glutGet` without `glutInit`
  inside `refine_xglod`): the "headless" benchmark was never headless and
  has been unrunnable as-is. Same class of issue exists in
  `demos/xgsilhouette.c`'s `refine_xglod` (works there only because GLUT
  is initialised first). OPEN.
- `demos/xgshadowvolume.c` does not use shadow volumes at all (its window
  title is literally "xgmshadow"); the real shadow-volume demo is
  `demos/xgmshadow.c`. Naming trap, documented in README. OPEN (cosmetic).
- The three silhouette demos' private `is_silhouette_edge()` copies were
  lifted into the library as `xg_topology_silhouette_edges()` and deleted
  from the demos (FIX-PLAN P2.5/P4.5); equivalence verified by 1081-line
  count-trace diff + byte-identical window captures + pre-key stdout diff.
- `xgsilhouette`/`xgmultisilhouette`/`slodsilhouette` are LIGHT-silhouette
  demos whose definition excludes boundary edges. On near-planar,
  open-boundary models (e.g. the heightmap `data/rle.xgm`) they legitimately
  compute ZERO silhouettes for any light position — verified byte-identical
  between the pre-refactor binary (all 1081 sweep lines "0 of 24066") and
  the post-refactor demos. Not a bug, but a demo/model pairing trap.
  Convex solids are near-degenerate demos too: a tetrahedron's light
  silhouette is ALWAYS the same 4-edge loop (the count literally cannot
  change; user-verified). Use non-convex closed models: `tools/mkgeom`
  generates `data/torus.xgm` (counts 54-88 across light positions) and
  `data/wrinkle.xgm` (harmonic-3 torus, counts 64-122 changing with
  every light angle); `tools/silcount <model.xgm>` prints the
  count-versus-light-position table.
- Synchronous sweeps: the 'n' (and 'm'/'b') light sweeps looped all 1080
  angles INSIDE the GLUT keyboard callback; GLUT cannot repaint during a
  callback, so users saw the light teleport to the final position with
  1081 silently-computed updates in the terminal. FIXED for 'n' in
  xgsilhouette (now a glutTimerFunc state machine, one animated angle
  per 16 ms tick, ~18 s full sweep); 'm'/'b' still synchronous.

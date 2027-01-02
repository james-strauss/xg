# XG Fix Plan

## CURRENT STATE (end of session 22): ALL PLANNED BATCHES DONE

Batches 1, 2, 3, 4, 4.5 and 5 are **complete** (details in the historic
plan below and per-item verdicts in `doc/XG-REVIEW.md`). Post-batch
housekeeping completed in sessions 22: D2 (every allocation checked),
D4 (library format-clean, `tools/fmtcheck.sh` gate), D8 (header/library
drift reconciled), D9 (active-polygon twins merged onto the edge rule —
fixing a latent demo-`c`-key desync — plus `#if 0` fossil triage).

Tally: 11 review claims retracted as phantoms, 6 real bugs fixed,
2 design calls kept. libXG no longer calls `exit()` at runtime (two
documented exceptions: `stack.c` internals, CLI usage errors).

### Remaining (backlog, unranked, each independent)

* **stack.c + red_black_tree disposition** (D3/D7 remainder): stack
  headline claims turned out phantom (already guarded) — remaining work
  is pop-empty-vs-node-0 error semantics + delete-or-quarantine decision
  for the dead third-party `red_black_tree.c`. **Owner decision pending.**
* **D10 shadow volumes**: fully implemented, never wired into the LOD
  pipeline — product decision, not a bug.
* **D5/D6 performance arc**: hoist per-pass work lists into XGLod; then
  attack O(n²) `xg_lod_test` / refine sweeps / per-frame silhouette
  list rebuilds. Biggest payoff, needs the probe anchors.
* **D9-adjacent dedup remaining**: three
  `xg_topology_get_active_polygons*`-adjacent variants review claim was
  D9 (handled); no dedup left there.
* **D12** `xg_lod_test` mutable_lod const-cast tidy-up.
* **D13** build-flag policy (ASAN/-Wall config first-class).
* Demo quality: `slodsilhouette.c` glutGet/init ordering; more
  `mkgeom` variants; `xgshadowvolume.c` vs `xgmshadow.c` naming trap
  (documented in README).
* Optional: umbrella `tools/run_all_checks.sh` for probes+fmtcheck+ASAN.

Validation workflow at any time:

    sh tools/build32.sh && sh tools/build_demos32.sh && sh tools/build_slod_probe32.sh
    for m in rle wrinklehi wrinkle torus; do ./src/build/xg_split_probe data/$m.xgm 100000 | tail -1; done
    for m in rle wrinklehi; do ./src/build/xg_slod_probe data/$m.xgm | tail -2; done
    ./src/build/xg_silhouette_probe data/rle.xgm | tail -1   # mismatches=0
    ./src/build/xg_units_acos_probe                           # B4 PASS
    sh tools/fmtcheck.sh                                      # format-clean
    LEAKS=1 sh tools/build_asan_slod_probe.sh "$PWD/data/wrinklehi.xgm"

Historic plan follows, kept verbatim for the record:

---

# Batch 1: Revive the Silhouette Subsystem

**Status: BATCH 1 DONE (session 20).** Commits: ef73721 (P1/A7),
eebfd7e (P2+P3/A1/A1c/B4/B5/C2), 03ae56d (P5 tooling), P4 (API rename +
deprecated wrappers), P2.5+P4.5 (library utility + demo convergence,
verified by count-trace diff and byte-identical pixel captures).
Deviation from plan: demo key-injection was unreliable under this
compositor, so equivalence was verified with deterministic stdout
count-traces (1081 sweep lines for xgsilhouette) plus initial-state
pixel captures instead of driven-interaction captures. New finding A8
(LEAFROOT) discovered and fixed mid-batch; B1 retracted as a review
false positive. Next: batch 2 (A2 split cascade).
Baseline commit: `c955b4e` (tag this as `review-baseline` before any fix
lands). Findings referenced as IDs from `doc/XG-REVIEW.md`.

## 1. Strategy (how this differs from the Clean3D approach)

The Clean3D reconstruction is byte-frozen against binary oracles and needs
a faithful/clean dual-build. **XG has no binary oracle** — the repository
*is* the original source. Here a fix means editing the library in place;
git history and `doc/XG-REVIEW.md` preserve the buggy behaviour for
reference. No `CL3D_CLEAN`-style mechanism is needed.

Safety argument for picking the silhouette subsystem first:

* It is the review's ranked fix #1 (finding A1): `xg_silhouette_build()`
  aborts *every single time* — `xglist.c:358` "adding item to null list"
  (reproduced, `doc/probes/xg_silhouette_probe.c`).
* **Blast radius is zero**: no demo and no library file calls
  `xg_silhouette_build/refine/delete` or the `xgSilhouette*` functions.
  The `demos/xgsilhouette.c` viewer implements its own silhouette logic
  through `XGView` and never touches this subsystem. An entire public API
  has been dead-on-arrival since the GList→XGList port (~2005).
* Several latent bugs in the same file (B1, B4, B5, C2) only become
  *live* once A1 is fixed, so they must be fixed in the same batch.

## 2. Scope — what changes

### P1. Core list hardening (`src/xglist.c`) — A7
* `xg_list_delete()`: add a `if (!list) return;` NULL guard
  (its siblings `xg_list_test` etc. are also deref-first; guard delete at
  minimum — callers legitimately do delete-then-recreate).
* Keep the `exit(1)` tripwire in `xg_list_add_item_start/end` on NULL
  lists: silent item loss would be worse. Call-site fixes (P2/P3) remove
  the need to trip it.

### P2. `build_adjacency_info()` (`src/xgsilhouette.c`) — A1, C2, B1
* Actually **create** the per-element lists the comments promise:
  `vertex_adjacent_half_edges[i] = xg_list_default(xg_list_new());`
  (likewise the three other adjacency arrays) instead of assigning NULL.
* Fix sentinel tests: `if (p1_index > 0)` →
  `if (p1_index != XG_NULL_INDEX)` (current code drops face 0 from every
  adjacency list *and* admits `-1` ghosts as `0xFFFFFFFF` face indices).
* `xg_silhouette_new()`: row allocations use
  `sizeof(CLnormal)`, `sizeof(CLvertex)`, `sizeof(unsigned int)`
  per array instead of `sizeof(unsigned int*)` (B1), and check
  `CL_MALLOC` results.

### P3. Visibility passes (`src/xgsilhouette.c`) — A1, B4, B5
* `update_visible_nodes()` / `update_visible_edges()`: replace the
  `xg_list_delete(x); x = NULL; … add_item(x, …)` pattern with
  delete-then-**recreate** (`x = xg_list_default(xg_list_new())`) so the
  add sites never see NULL.
* Restore the commented-out `free(nodes_visited)` at the end of
  `update_visible_nodes()` (B4 — per-frame leak).
* `edge_visibility()`: guard the ghost case — if
  `half_edge_opposite->boundary == true` (or `left_face == XG_NULL_INDEX`)
  return `XG_EDGE_VISIBILITY_SILHOUETTE` before indexing
  `primitive_facings[prim2_index]` (B5 — OOB read *and write* at index
  `-1` on any open-boundary mesh).
* Fix `%d` printing of `unsigned int` indices in this file (cosmetic,
  same diff).

### P4. API reconciliation (`include/xg.h`, `src/xgsilhouette.c`)
* Rename the stale camelCase implementations to the snake_case names the
  header already declares (`xgSilhouetteGetMesh` → `xg_silhouette_get_mesh`
  etc.). Nothing calls them, so this is free; keep temporary camelCase
  forwarding wrappers (marked deprecated) for external unknowns.
* `xg_silhouette_get_mesh()` currently hacks `CLmesh` internals
  directly (aliases model vertices into the mesh — invites double-free
  via `clDeleteMesh`). At minimum document the aliasing loudly in the
  function comment; behaviour unchanged in this batch.
* Delete the four phantom declarations that no longer match anything
  once renames land (history preserves them).

### P2.5. New library utility lifted from the demos (implementation
phase addition)
The three silhouette demos each contain a near-identical
`is_silhouette_edge()` (~90 lines x3) that computes silhouettes on **any
`XGTopology` at the current LOD w.r.t. an arbitrary viewpoint/light**
— semantically *different* from `XGSilhouette` (which answers "what to
refine" on the fine hierarchy). The demo copies carry 15+ years of fixes
the library never got (they handle `(unsigned)-1` opposite faces — the
exact C2/B5 class bug). Lift the demo version into libXG as
`xg_topology_silhouette_edges(topology, viewpoint, result_array)`;
it also becomes the ground-truth oracle for P5.

### P4.5. Demos converge on the utility
Delete the three private `is_silhouette_edge()` copies (and their
surrounding duplicated walks) from `demos/xgsilhouette.c`,
`demos/xgmultisilhouette.c` (per-light parameter), and
`demos/slodsilhouette.c`; call the library utility instead. These demos
*run today*, so verify with before/after pixel capture (Xvfb/xwd recipe
from the Clean3D sessions) — all three windows must render identically.

### P5. Verification battery
1. **Baseline pinned first**: run `xg_silhouette_probe` (pre-fix build) →
   recorded abort. Tag `review-baseline`.
2. **Probe upgraded** (`doc/probes/xg_silhouette_probe.c`): after fix,
   expect `build → refine → get_mesh` to complete, `visible_edges` length
   > 0, and **exit 0**.
3. **Ground truth check inside the probe**: brute-force reference
   silhouette count (naive per-edge front/back facingness pair test +
   boundary edges, computed directly from the model) vs
   `sil->visible_edges->length`. Two models exercise both regimes:
   * tetrahedron `.xgm` — closed manifold, no boundaries;
   * heightmap `.xgm` (open boundary) — exercises B5's ghost-edge path.
4. **Sanitizer run**: rebuild libXG + probe `-m32 -fsanitize=address`
   using the 32-bit ASAN runtime (same setup as Clean3D session 18);
   also `MALLOC_CHECK_=3` non-ASAN run. Expect zero errors. (This also
   catches the B1 sizeof class of bugs on future changes.)
5. **Full demo build**: `make -C demos` must still build all 37
   (the list-delete guard is the only globally visible change).
6. Optional live check: a 15-line GLUT harness rendering
   `get_mesh`'s GL_LINES over the heightmap model, captured via the
   session-14 Xvfb/xwd recipe.

### P6. Documentation
* Mark A1, A7, B1, B4, B5, C2 **FIXED** in `doc/XG-REVIEW.md` (keep text,
  add status + commit hash; this file is the register).
* Update `doc/probes/README.md` expected results (probe now exits 0).

## 3. Explicit non-goals (later batches, in order)

* **Batch 2**: A2 — DONE, FULLY (session 20, two fix rounds):
  *Round 1*: root cause was a one-line frontier-bookkeeping bug in
  `xg_lod_node_split()` (`list_positions[child1] = active_nodes->first`
  instead of the appended link) + a missing cycle guard in
  `split_nodes_list()`; two ASAN-found latent fixes ride along
  (B7 sentinel OOB, `xg_lod_test` layer typo). All closed models pass
  the SLOD orbit + bottom-up cascade probes.
  *Round 2 ("the honest remainder")*: the open-boundary (`rle`)
  residual turned out to be wild heap stores through unvalidated
  second-level link indices in `split_edge_topology()`'s boundary
  patches, seeded by `xg_list_highest()` returning freed memory (B9)
  and compounded by `xg_list_sort()` freeing its argument (B8). Fixed
  with bounds guards on every chained store, a snapshot/rollback
  verified-split gate around `xg_lod_refine_add_detail()` (with an
  interceptable-exit `setjmp` guard), and array bounds checks in
  `xg_topology_walk_next()`. `xg_split_probe` now PASSES on all four
  models (rle refuses all root splits but stays valid); ASAN-clean;
  live `b` orbits on both historic crash models error-free.
  A2 is CLOSED. See `doc/XG-REVIEW.md` A2 for the full anatomy.
* **Batch 3**: ~~B2~~ — RETRACTED session 21: B2 was a review false
  positive (`xgview_silhouette.c` has no memcpy/list code at all; see
  `doc/XG-REVIEW.md` B2 for the verification). Remaining Batch 3 scope:
  ~~B3~~ — DONE session 21: real leaks were the `get_lowest_LOD`
  active_nodes replacement, the `xg_lod_delete` active_polygons inner
  layer, and two NEW-list accessor leaks (`split_edge_mesh` per split,
  `xg_lod_test` per face); all fixed, LSAN residual is now exclusively
  Clean3D CL-18 (proven faithful vs the original binary via
  `clean3d/tests/oracle_cl18_leak.c`; `LEAKS=1` added to
  `tools/build_asan_slod_probe.sh`). The review's
  `node_visibilities`/`node_index_array` claims were phantom (see
  XG-REVIEW B3). ~~A3/A4~~ — RETRACTED session 21: neither exists
  (no creator deref in `xg_lod_default`; `xg_lod_node_add()` was never
  in the tree — see XG-REVIEW A3/A4 for proof). `xg_list_link_copy()`
  dead code DELETED (header + definition). **Batch 3 CLOSED.**
* **Batch 4**: DONE session 21. C10 unit audit: library cone algebra is
  uniformly DEGREES (core claim retracted with disassembly-derived
  authority + runtime probe); the real bug was xgmrender's pinhole
  `view_scale` keys, fixed to degree semantics. All raw `acos()` in cone
  paths replaced by new clamping `xg_acos()` helper; C9's `h = d`
  collapse kept as defensible design, its acos fixed, NaN-inside-sphere
  traced to Clean3D's faithful `cluSetConeSphereVertex` (deferred to a
  CLEAN variant), directional lights still unhandled. Anchor probe
  `doc/probes/xg_units_acos_probe.c` ("B4 PASS").
* **Batch 4.5 (C-list audit, session 21)**: DONE. Reproduce-first pass
  over every remaining C item: RETRACTED C1, C4, C5, C7, C11, C12
  (functions/if(0)s/counters that do not exist — review false positives
  #5–#10); C3 was A2 (already fixed); C6 (missing `opposite` in
  `xg_half_edge_equal`) fixed; C8 sign claim retracted, 40-line facing
  duplication merged into `primitive_facing()`; dead
  `xg_topology_write_region_dot_file` declaration removed.
* **Batch 5**: DONE session 21 — every live library `exit(1)` converted
  to a reported error return (bool node_split/node_collapse API change;
  NULL walks/accessors with guarded callers; TECC answers instead of
  dying; A2/A6 signatures are now return values). Exceptions documented
  in XG-REVIEW D1 (stack.c internals, CLI usage). Batch-2 setjmp/exit
  interpose kept as backstop. Verified: 4/4 split probes, 2/2 slod
  probes + leak pass, silhouette oracle 0 mismatches, B4 PASS, 37/37
  demos, 60 s live `b` orbits on wrinklehi AND rle with zero errors,
  ASAN clean.

## 4. Rollback & risk

* Each phase (P1–P4) is a separate commit; bisect-friendly.
* The only change visible to *existing working* code is the P1
  `xg_list_delete` NULL guard (strictly more permissive) and the P2
  `> 0` → `!= XG_NULL_INDEX` fixes (only used in the dead file).
* Worst case: `git revert` the batch; baseline tagged.

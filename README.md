XG (eXperimental Geometry)
==========================

A C library for **view-dependent, progressive mesh simplification** (mesh
LOD). XG builds a half-edge topology over a mesh, reduces it to a coarse
base mesh while recording every removal in a **merge tree**, and then
re-adds detail on demand — optionally only where the current viewpoint
needs it (silhouette- and cone-based visibility).

* Author: James Strauss
* Contributors: Philip Hagen, Nick Lowe (see `AUTHORS`)
* Home (historical): http://www.onetwenty.org/
* License: BSD 3-Clause (see `LICENSE`)

The library is ~20,000 lines of C across 27 source files, plus 37 demo
programs under `demos/`.


What it does
------------

* **Half-edge topology** (`xgtopology*.c`, `xghalf_edge.c`) — a manifold
  mesh representation supporting edge collapse and vertex split, with
  boundary/ghost-edge handling.
* **Merge-tree LOD** (`xgmerge_tree*.c`, `xglod.c`, `xgnode.c`) — a
  simplification hierarchy of `XGNode`s built by repeatedly collapsing the
  lowest-cost edge; an `XGLod` tracks the currently active set of nodes and
  the polygon buffer that OpenGL draws.
* **Edge-cost metrics** (`xgedgecostmetrics.c`) — selectable collapse
  costs (quadric error, plane/normal deviation, edge length, triangle
  quality, and others) driving a red-black priority queue
  (`red_black_tree.c`).
* **View-dependent refinement** (`xgview*.c`, `xgsilhouette.c`) — cone /
  sphere / plane visibility tests to decide which parts of the hierarchy
  to refine for a given viewpoint, including silhouette-edge detection.
* **Shadow volumes** (`xgshadow_volume.c`) — sphere-occluder shadow-volume
  construction and intersection tests.

All public types and functions are declared in `include/xg.h`.


Dependencies
------------

XG is the **client** of the [Clean3D / CL toolkit][clean3d]. It links
against four Clean3D libraries and expects their headers to be on the
include path (the Makefiles look in `$(HOME)/include`):

| Library   | Header       | Provides                                    |
|-----------|--------------|---------------------------------------------|
| `libCL`   | `cl.h`       | core geometry types (vertex, mesh, model…)  |
| `libCLU`  | `clu.h`      | math / utility helpers                       |
| `libCLIO` | `clio.h`     | model + image loaders (PNG, JPEG, TGA, 3DS)  |
| `libCLUT` | `clut.h`     | small utilities used by the demos            |

It also uses OpenGL, GLU and GLUT (demo/windowing). Historically built and
run on 32-bit Linux (and Darwin); see [Portability](#portability) for
modern-system notes.

[clean3d]: https://github.com/james-strauss/clean3d


Building
--------

Install the four Clean3D libraries and their headers first (they install to
`$(HOME)/lib` and `$(HOME)/include`), then from the top of the tree:

    make                # build libXG, install to ~/lib + ~/include, build docs + demos

Individual targets:

    make -C src lib         # build libXG.so (libXG.dylib on macOS) only
    make -C src libdebug    # ...with debug symbols (-ggdb -O0)
    make -C demos           # build the demo programs
    make install_home       # build + install lib and public headers to ~/lib, ~/include
    make clean

The build is architecture-aware (`_ARCH=Linux` or `Darwin`); override with
`make _ARCH=Linux ...` if `uname -s` is not what you want.


Demos
-----

37 example programs in `demos/` exercise the library end to end. The most
useful starting points:

| Demo             | What it shows                                              |
|------------------|-----------------------------------------------------------|
| `xgmrender`      | load an `.xgm` model and render it in a GLUT window        |
| `xgmshowtecc`    | render the TECC (collapse legality) edge set               |
| `xgtreebuilder`  | build a merge tree from a model and report the reduction   |
| `xgtreeviewer`   | interactively walk the merge-tree hierarchy                |
| `xgsilhouette`   | view-dependent silhouette-based refinement                 |
| `xgmshadow`      | sphere-occluder shadow-volume construction and culling     |
| `intersecttest`  | cone/sphere/shadow-volume intersection micro-benchmarks    |
| `xglisttest`, `rbtest`, `xgtopologytest` | data-structure unit-style checks |

Build them with `make -C demos`; binaries land in `demos/`. Note that the
viewers read XG's own binary model format (`.xgm`, via `xg_model_read`),
not the Clean3D loaders directly. (Demo names are not always accurate to
their contents: e.g. `xgshadowvolume.c` is actually an LOD-render viewer —
`xgmshadow.c` is the shadow-volume demo.)

Several demos also have Doxygen documentation; `make docs` builds it using
`doc/Doxyfile`.


## Project status
-------------

This source underwent a full **review-and-repair campaign (sessions
19-22)**: every finding was first required to *reproduce* against the
`review-baseline` tag, then fixed with regression probes as the gate.
The record lives in **`doc/XG-REVIEW.md`** (per-item verdicts) and
**`doc/FIX-PLAN.md`** (batches + remaining backlog). Headlines:

* The once-dead silhouette subsystem is alive and validated against a
  brute-force oracle; the split-cascade crash family (incl. open-boundary
  meshes) is closed via a verified-split gate with snapshot/rollback.
* libXG no longer terminates the host application: every runtime
  `exit(1)` became a reported error return (`xg_lod_node_split/collapse`
  are now `bool`); two documented exceptions remain (`stack.c`
  internals, CLI usage errors).
* Every allocation checks its result; the library compiles format-clean
  under `-Wall -Wformat -Wformat-signedness` (`tools/fmtcheck.sh`).
* The header now matches the library (ghost declarations deleted, real
  ones promoted); dormant `#if 0` regions triaged, each kept one marked.
* Honest accounting: of ~20 headline review claims, **11 turned out to
  be phantoms** and are retracted inline; **6 real bugs** (two latent,
  found while repairing) are fixed; 2 design calls documented.
* Known faithful quirk dependency: `clCopyMesh` in Clean3D leaks
  texcoords/edgeflags (CL-18, proven identical in the original 2007
  binary); the LSAN-based leak gate whitelists exactly that frame.

The regression harness is `doc/probes/` (see its README): a silhouette
oracle probe, a headless SLOD orbit probe (with polygon-bookkeeping
assertions and full teardown for leak checks), a split-cascade probe on
four models, and a cone-units/acos anchor — plus 32-bit ASAN/LSAN
scripts under `tools/`. All green as of session 22.
-----------

The source is from 2004–2014 and was built as 32-bit Linux / macOS code
with GCC. On a modern 64-bit Linux box you will likely want multilib
(`-m32`) and to link the Clean3D libraries built for the same ABI. Two
things to expect regardless of platform:

* The PNG path inherits Clean3D's libpng version-string ABI check; see the
  Clean3D README for the `CLIO_LIBPNG_VERSION` workaround.
* `red_black_tree.c` / `red_black_tree.h` are third-party (attributed in
  `LICENSE`) and currently **dead code**: nothing in the library, demos
  or tools calls the RBTree API (the merge-tree ordering it was vendored
  for ended up using `XGList`s). Their disposition is an open decision
  (see FIX-PLAN backlog).


Layout
------

    include/    public headers: xg.h, stack.h, red_black_tree.h
    src/        library sources -> libXG.so / libXG.dylib
    demos/      37 example programs
    doc/        Doxygen config, XG-REVIEW.md, FIX-PLAN.md, probes/
    tools/      modern 32-bit build scripts (build32.sh et al.), ASAN/LSAN
                probe scripts, fmtcheck.sh, mkgeom (test-model generator),
                silcount, silhouette_tour
    LICENSE     BSD 3-Clause, with third-party attribution
    AUTHORS     James Strauss, Philip Hagen, Nick Lowe

The `tools/*.sh` scripts are the *validated* modern workflow (32-bit,
against the reconstructed Clean3D); the original `make` flow above is
the historical one.

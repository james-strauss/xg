XG (eXperimental Geometry)
==========================

A C library for **view-dependent, progressive mesh simplification** (mesh
LOD). XG builds a half-edge topology over a mesh, reduces it to a coarse
base mesh while recording every removal in a **merge tree**, and then
re-adds detail on demand — optionally only where the current viewpoint
needs it (silhouette- and cone-based visibility).

* Author: James Strauss (james@onetwenty.org)
* Contributors: Philip Hagen, Nick Lowe (see `AUTHORS`)
* Home (historical): http://www.onetwenty.org/
* License: BSD 3-Clause (see `LICENSE`)

The library is ~19,300 lines of C across 27 source files, plus 37 demo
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


Known issues
------------

A full code review of this library, with **empirically reproduced crash
probes and a ranked fix plan**, lives in:

* **`doc/XG-REVIEW.md`** — the review.
* **`doc/probes/`** — standalone reproductions of two proven crashes,
  with a build recipe:
  * the silhouette subsystem aborts on first use (NULL-list port bug);
  * splitting the root node of the lowest LOD terminates the process.

Headline findings: the core LOD machinery (merge tree, red-black edge-cost
queue, topology collapse) works end to end, but three subsystems —
silhouette, split-upward LOD construction, and everything behind the
`#if 0` guards — have never executed successfully. See the review for
details before building on those paths.


Portability
-----------

The source is from 2004–2014 and was built as 32-bit Linux / macOS code
with GCC. On a modern 64-bit Linux box you will likely want multilib
(`-m32`) and to link the Clean3D libraries built for the same ABI. Two
things to expect regardless of platform:

* The PNG path inherits Clean3D's libpng version-string ABI check; see the
  Clean3D README for the `CLIO_LIBPNG_VERSION` workaround.
* `red_black_tree.c` / `red_black_tree.h` are third-party (attributed in
  `LICENSE`); the `-DNDEBUG` build disables the `assert()`s that are their
  only bounds checks.


Layout
------

    include/    public headers: xg.h, stack.h, red_black_tree.h
    src/        library sources -> libXG.so / libXG.dylib
    demos/      37 example programs
    doc/        Doxygen config + XG-REVIEW.md (+ probes/)
    LICENSE     BSD 3-Clause, with third-party attribution
    AUTHORS     James Strauss, Philip Hagen, Nick Lowe

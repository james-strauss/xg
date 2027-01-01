# XG crash probes (session 19)

Reproduce the proven crashes documented in `docs/XG-REVIEW.md` (A1, A2).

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

Expected results on a healthy .xgm:
- xgtest1: "adding item to null list" then exit code 1   (XG-REVIEW A1)
- xgtest2: "(1000) ..." split_nodes dump, exit code 1    (XG-REVIEW A2)

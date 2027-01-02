#!/bin/sh
# D4 regression guard: the library compiles format-clean under
# -Wall -Wformat -Wformat-signedness.  Fails if any format warning
# reappears (the 2007 -w / -Wno-format flags used to hide these).
set -e
cd "$(dirname "$0")/../src"
CLINC="$HOME/working/clean/include"
EXTINC="$HOME/working/clean/external/prefix/usr/include"
n=0
for f in *.c; do
    w=$(gcc -m32 -fsyntax-only -std=c99 -I../include -I"$CLINC" -I"$EXTINC" \
	    -Wall -Wformat -Wformat-signedness "$f" 2>&1 | grep -c 'Wformat' || true)
    if [ "$w" != "0" ]; then
	echo "FORMAT WARNINGS: $f ($w)"
	gcc -m32 -fsyntax-only -std=c99 -I../include -I"$CLINC" -I"$EXTINC" \
	    -Wall -Wformat -Wformat-signedness "$f" 2>&1 | grep 'Wformat' || true
	n=$((n+w))
    fi
done
if [ "$n" != "0" ]; then
    echo "FAIL: $n format warning(s)"; exit 1
fi
echo "fmtcheck PASS: library is format-clean"

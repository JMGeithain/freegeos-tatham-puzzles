#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
flags='-std=c99 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -DNO_TGMATH_H -DHAVE_STDINT_H=1'
gcc $flags -Iheap-shim -I../upstream ../geos/alloc.c allocator-check.c -o build/allocator-check
ASAN_OPTIONS=detect_leaks=0 build/allocator-check > allocator-results.log 2>&1
cat allocator-results.log

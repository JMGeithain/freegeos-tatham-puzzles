#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p lowmem-build
gcc -std=c99 -g -O1 -fsanitize=address,undefined \
    -fno-omit-frame-pointer -DNO_TGMATH_H -DHAVE_STDINT_H=1 \
    -Ilowmem-shim -I. -I../upstream \
    lowmem-alloc.c lowmem-telemetry-test.c -o lowmem-build/telemetry-check
ASAN_OPTIONS=detect_leaks=0 lowmem-build/telemetry-check

#!/bin/sh
# Run run-engine-checks.sh once first to provide the shared host objects.
set -eu
cd "$(dirname "$0")"
test -f build/engine-check.o
mkdir -p lowmem-parser-build
upstream=$(cd ../upstream && pwd)
flags='-std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -DCOMBINED -DNO_TGMATH_H -DHAVE_STDINT_H=1'
for name in range tracks unruly signpost; do
    gcc $flags -I"$upstream" -Ibuild -c "$upstream/$name.c" -o "build/$name.o"
done
gcc $flags -I"$upstream" -Ibuild -c lowmem-parser-check.c -o lowmem-parser-build/parser-check.o
objects=$(find build -maxdepth 1 -name '*.o' ! -name engine-check.o -print)
gcc $flags lowmem-parser-build/parser-check.o $objects -lm -o lowmem-parser-build/parser-check
: > lowmem-parser-host-results.log
for name in range tracks unruly signpost; do
    ASAN_OPTIONS=detect_leaks=0 timeout 90 lowmem-parser-build/parser-check "$name" "$upstream" generate >> lowmem-parser-host-results.log 2>&1
done
cat lowmem-parser-host-results.log

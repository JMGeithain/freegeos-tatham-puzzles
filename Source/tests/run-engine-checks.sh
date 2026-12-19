#!/bin/sh
# Host verification only. Requires gcc, perl, timeout; no GTK or GEOS runtime.
set -eu
cd "$(dirname "$0")"
mkdir -p build
upstream=$(cd ../upstream && pwd)
perl -ne 'if (/^puzzle\((\w+)/ && $1 ne "nullgame") { print "GAME($1)\n" }' "$upstream/CMakeLists.txt" > build/generated-games.h
sources='combi divvy draw-poly drawing dsf findloop grid latin laydomino loopgen matching midend misc penrose penrose-legacy random sort tdq tree234 version hat spectre printing'
flags='-std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -DCOMBINED -DNO_TGMATH_H -DHAVE_STDINT_H=1'
for name in $sources $(sed -n 's/GAME(\(.*\))/\1/p' build/generated-games.h); do
    if [ ! -f "build/$name.o" ] || [ "$upstream/$name.c" -nt "build/$name.o" ] || [ ../geos/calls.h -nt "build/$name.o" ] || [ -n "$(find "$upstream" -maxdepth 1 -name "*.h" -newer "build/$name.o" -print -quit)" ]; then
        gcc $flags -I"$upstream" -Ibuild -c "$upstream/$name.c" -o "build/$name.o"
    fi
done
gcc $flags -I"$upstream" -Ibuild -c engine-check.c -o build/engine-check.o
gcc $flags build/*.o -lm -o build/engine-check
if [ "${1-fixture}" = generate ]; then
    log=generation-results.log
    extra=generate
else
    log=results.log
    extra=
fi
: > "$log"
fail=0
for name in $(sed -n 's/GAME(\(.*\))/\1/p' build/generated-games.h); do
    echo "CHECK $name" >> "$log"
    if ASAN_OPTIONS=detect_leaks=0 timeout 90 build/engine-check "$name" "$upstream" $extra >> "$log" 2>&1; then
        tail -1 "$log"
    else
        echo "FAIL $name (see $log)"
        fail=1
    fi
done
exit "$fail"

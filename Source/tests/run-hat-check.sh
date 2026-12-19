#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p hat-build
gcc -std=c99 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DNO_TGMATH_H -I../upstream hat-check.c ../upstream/hat.c \
    ../upstream/random.c ../upstream/malloc.c -lm -o hat-build/hat-check
ASAN_OPTIONS=detect_leaks=0 hat-build/hat-check > hat-build/hat-check.actual
cmp hat-check.expected hat-build/hat-check.actual
perl check-hat-tables.pl
echo "PASS: 60 compact hat tilings match upstream vertex sequences"

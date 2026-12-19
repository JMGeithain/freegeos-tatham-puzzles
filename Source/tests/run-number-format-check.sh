#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
gcc -std=c99 -g -O1 -Wall -Wextra -fsanitize=address,undefined \
    -fno-omit-frame-pointer -ffunction-sections -fdata-sections \
    -D_pascal= \
    -Iheap-shim -I../upstream ../geos/compat.c number-format-check.c \
    -Wl,--gc-sections -lm -o build/number-format-check
ASAN_OPTIONS=detect_leaks=0 build/number-format-check > number-format-results.log 2>&1
cat number-format-results.log

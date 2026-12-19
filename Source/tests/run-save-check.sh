#!/bin/sh
set -eu
test_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
test_sdk=${GEOS_SDK:-"$test_root/../sdk-research/sdk"}
mkdir -p "$test_root/tests/build"
gcc -std=c99 -fpack-struct=1 -I"$test_sdk/CInclude" \
    -I"$test_root/upstream" -I"$test_root/geos" \
    "$test_root/tests/save-selftest.c" "$test_root/geos/save.c" \
    -o "$test_root/tests/build/save-selftest"
"$test_root/tests/build/save-selftest"

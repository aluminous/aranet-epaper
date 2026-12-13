#!/bin/sh
# Tests the history storage (src/store.cpp) on a computer, in a temporary folder.
set -e
cd "$(dirname "$0")/.."
OUT=.pio/store_test
rm -rf $OUT && mkdir -p $OUT/data
c++ -std=c++17 -Wall -Isrc tools/store_test.cpp src/store.cpp -o $OUT/test
$OUT/test $OUT/data

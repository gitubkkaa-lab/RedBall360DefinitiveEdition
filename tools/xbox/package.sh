#!/bin/sh
# Builds the Xbox 360 title and puts it with its data in release/RedBall360, ready to copy to the console.
#   XSDK=/path/to/xsdk tools/xbox/package.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
: "${XSDK:?set XSDK to the xsdk checkout (built with make)}"
BUILD=${BUILD:-$ROOT/build/xbox}
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$XSDK/cmake/xsdk.cmake"
cmake --build "$BUILD" -j"$(nproc)"
OUT=$ROOT/release/RedBall360
rm -rf "$OUT"
mkdir -p "$OUT"
cp "$BUILD/redball360.xex" "$OUT/default.xex"
cp -r "$ROOT/data" "$OUT/data"
echo "ready: $OUT"

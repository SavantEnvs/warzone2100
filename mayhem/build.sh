#!/usr/bin/env bash
# mayhem/build.sh: build wzmaplib (+ ZipIOProvider, quickjs-wz) sanitized, the libFuzzer
# harnesses and their -standalone reproducers, and upstream's standalone unit tests (normal flags).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS"
B="$SRC/build_fuzz"          # gitignored by upstream's /build_*/
# 1) wzmaplib and ZipIOProvider (C++), instrumented with the sanitizers and SanCov
#    (-fsanitize=fuzzer-no-link). quickjs-wz (the only C code here; CMAKE_C_FLAGS reach only it)
#    is instrumented too, because a crafted game.js drives the interpreter. Its one relaxed check
#    is UBSan's -fsanitize=function: quickjs calls its allocator hooks (s->realloc_func at
#    quickjs/cutils.c:123, js_malloc_usable_size, ...) through pointers whose prototype differs
#    from the callee's (void* vs JSRuntime*/opaque), which halts every input at interpreter
#    start-up. Everything else (ASan, the rest of UBSan) stays on and halting.
QJS_FLAGS="$SANITIZER_FLAGS -fno-sanitize=function -fsanitize=fuzzer-no-link -O1"
cmake -S "$SRC/mayhem" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS="$QJS_FLAGS $DEBUG_FLAGS" \
  -DCMAKE_CXX_FLAGS="$FLAGS -fsanitize=fuzzer-no-link" \
  -DWZMAPLIB_ENABLE_ZIPIOPROVIDER=ON
cmake --build "$B" -j"$MAYHEM_JOBS" --target wzmaplib ZipIOProvider qjs

LIBQJS=$(find "$B/quickjs-wz" -name 'libqjs.a' | head -1)
INC=(-I"$SRC/lib/wzmaplib/include" -I"$SRC/lib/wzmaplib/plugins/ZipIOProvider/include"
     -I"$SRC/3rdparty/optional-lite/include" -I"$SRC")
LIBS=("$B/wzmaplib/libZipIOProvider.a" "$B/wzmaplib/libwzmaplib.a" "$LIBQJS" -lzip -lz -lbz2 -lm -lpthread -ldl)

$CC $FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"
$CXX $FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/lsan_off.o"
$CXX $FLAGS -std=c++17 -c "$SRC/lib/sequence/vp9_bitstream.cpp" -I"$SRC" -fsanitize=fuzzer-no-link -o "$B/vp9_bitstream.o"

for h in fuzz_map_package fuzz_map_data fuzz_map_objects fuzz_map_script fuzz_level_details fuzz_vp9_bitstream; do
  extra=("${LIBS[@]}")
  [ "$h" = fuzz_vp9_bitstream ] && extra=("$B/vp9_bitstream.o")
  $CXX $FLAGS -std=c++17 "${INC[@]}" -c "$SRC/mayhem/harnesses/$h.cpp" -fsanitize=fuzzer-no-link -o "$B/$h.o"
  $CXX $FLAGS $LIB_FUZZING_ENGINE "$B/$h.o" "$B/lsan_off.o" "${extra[@]}" -o "$SRC/$h"
  $CXX $FLAGS "$B/standalone_main.o" "$B/$h.o" "$B/lsan_off.o" "${extra[@]}" -o "$SRC/$h-standalone"
done

# 2) Upstream's own dependency-free unit tests (root CMakeLists builds them as standalone
#    executables behind WZ_BUILD_*_TEST options; same sources, normal flags).
T="$SRC/build_tests"
mkdir -p "$T"
$CXX -O1 -std=c++17 $COVERAGE_FLAGS -I"$SRC" "$SRC/tests/vp9_bitstream_test.cpp" "$SRC/lib/sequence/vp9_bitstream.cpp" -o "$T/vp9_bitstream_test"
$CXX -O1 -std=c++17 $COVERAGE_FLAGS -I"$SRC/src" -I"$SRC" "$SRC/tests/terrain_surface_test.cpp" -o "$T/terrain_surface_test"
# wzmaplib test runner: loads upstream's bundled maps through the public API (normal flags).
cmake -S "$SRC/mayhem" -B "$T/wzmaplib" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build "$T/wzmaplib" -j"$MAYHEM_JOBS" --target wzmaplib qjs
LIBQJS_T=$(find "$T/wzmaplib/quickjs-wz" -name 'libqjs.a' | head -1)
$CXX -O1 -std=c++17 $COVERAGE_FLAGS -I"$SRC/lib/wzmaplib/include" -I"$SRC/3rdparty/optional-lite/include" \
  "$SRC/mayhem/maploadcheck.cpp" "$T/wzmaplib/wzmaplib/libwzmaplib.a" "$LIBQJS_T" -lm -lpthread -ldl -o "$T/maploadcheck"

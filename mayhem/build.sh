#!/usr/bin/env bash
# mayhem/build.sh — build lagrange's lib/core + bundled the_Foundation with the sanitizers and link
# the libFuzzer harnesses in mayhem/harnesses/, plus a normal-flags build for mayhem/test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
# the_Foundation's object model calls every class's init/deinit through a generic `void (*)(void *)`
# pointer (class.c), which UBSan's `function` check reports on the first object deleted; and its
# Block code passes NULL with size 0 to memcpy (appendData_Block on an empty range, e.g. from
# absoluteUrl_String on any file: URL), which `nonnull-attribute` reports. Relax just those two
# checks, plus `pointer-overflow`, which reports NULL+0 from its empty-Array iterators
# (constEnd_Array via init_GmRebase on every document). ASan and the rest of UBSan stay on and halting.
[ -z "$SANITIZER_FLAGS" ] || SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=function,nonnull-attribute,pointer-overflow"
# SanCov on the library AND the harness TUs (LIB_FUZZING_ENGINE only instruments what it links).
FUZZ_CFLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

# Core library only: no GUI/TUI (needs SDL3/ncurses), no optional media codecs. Build dirs match
# upstream's `build-*/` .gitignore entry.
CMAKE_COMMON=(-DCMAKE_BUILD_TYPE=Release -DENABLE_GUI=OFF -DENABLE_TUI=OFF
  -DENABLE_MPG123=OFF -DENABLE_OPUS=OFF -DENABLE_WEBP=OFF -DENABLE_JXL=OFF
  -DENABLE_FRIBIDI=OFF -DENABLE_HARFBUZZ=OFF -DTFDN_ENABLE_WARN_ERROR=OFF)

# 1) Sanitized project build (the fuzzed code is instrumented too). The TUI app (clagrange) is
#    built as well: its objects carry the document parser/layout for harnesses/tui/.
cmake -S . -B build-fuzz "${CMAKE_COMMON[@]}" -DENABLE_TUI=ON \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target core the_Foundation tuiapp

# A minimal resource pack (VERSION + compiled English UI strings + the en-US hyphenation patterns),
# built the way app/CMakeLists.txt packages resources.lgr, and embedded into the harnesses/oracle so pages that use UI strings
# (Atom feed index, Gopher menus) render as in the app without reading an absolute path.
make_resources() {
  local out="$1"
  mkdir -p "$out/res/lang" "$out/res/hyphen"
  cp "$SRC/app/res/hyphen/en-us.txt" "$out/res/hyphen/en-us.txt"
  cmake -DPO_DIR="$SRC/app/po" -DOUT_DIR="$out/res/lang" -DLANGS=en -P "$SRC/cmake/PoCompile.cmake"
  printf '%s' "2.0.5" > "$out/res/VERSION"
  rm -f "$out/resources.lgr"
  (cd "$out/res" && zip -q -X "$out/resources.lgr" VERSION lang/en.bin hyphen/en-us.txt)
  python3 -I "$SRC/mayhem/embed_blob.py" "$out/resources.lgr" "$out/resources_blob.c" lagrangeResources
}
make_resources "$SRC/build-fuzz"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c build-fuzz/resources_blob.c -o build-fuzz/resources_blob.o

FDN_LIB=$(find build-fuzz/lib/the_Foundation -maxdepth 1 -name 'lib_Foundation*.a' | head -1)
FDN_INC=$(dirname "$(find build-fuzz/lib/the_Foundation -name config.h -path '*the_Foundation*' | head -1)")
INCS=(-Ilib/core/include -Ilib/the_Foundation/include -I"$FDN_INC" -I"$(dirname "$FDN_INC")")
LIBS=(build-fuzz/lib/core/libcore.a "$FDN_LIB" -lssl -lcrypto -lz -lpcre2-8 -lunistring -lm -lpthread)
DEFS=(-std=gnu11 -DLAGRANGE_APP_VERSION=\"2.0.5\" -DLAGRANGE_ENABLE_GUPPY=1)

$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.c -o build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o

# App-level parsers that depend only on lib/core + the_Foundation (tinylog feeds, sync data): the
# app has no library target, so compile those two sources into a small archive.
APP_OBJS=()
for src in tinylog syncdata; do
  $CC $FUZZ_CFLAGS "${DEFS[@]}" "${INCS[@]}" -Iapp/src -c "app/src/$src.c" -o "build-fuzz/app_$src.o"
  APP_OBJS+=("build-fuzz/app_$src.o")
done
rm -f build-fuzz/libappparsers.a
ar rcs build-fuzz/libappparsers.a "${APP_OBJS[@]}"
LIBS=(build-fuzz/libappparsers.a "${LIBS[@]}")

for h in mayhem/harnesses/fuzz_*.c; do
  n=$(basename "$h" .c)
  $CC $FUZZ_CFLAGS "${DEFS[@]}" "${INCS[@]}" -Iapp/src -c "$h" -o "build-fuzz/$n.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/$n.o" build-fuzz/lsan_off.o build-fuzz/resources_blob.o \
    "${LIBS[@]}" -o "/mayhem/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS build-fuzz/standalone_main.o "build-fuzz/$n.o" build-fuzz/lsan_off.o build-fuzz/resources_blob.o \
    "${LIBS[@]}" -o "/mayhem/$n-standalone"
done

# App harnesses (mayhem/harnesses/tui/): compiled with tuiapp's own definitions/includes and linked
# against every clagrange object except main.c (the app has no library target).
TUI_FLAGS=build-fuzz/app/CMakeFiles/tuiapp.dir/flags.make
TUI_DEFS=$(sed -n 's/^C_DEFINES = //p' "$TUI_FLAGS")
TUI_INCS=$(sed -n 's/^C_INCLUDES = //p' "$TUI_FLAGS")
mapfile -t TUI_OBJS < <(find build-fuzz/app/CMakeFiles/tuiapp.dir -name '*.o' ! -name 'main.c.o' | LC_ALL=C sort)
TUI_LIBS=("${TUI_OBJS[@]}" build-fuzz/lib/sealcurses/libsealcurses.a build-fuzz/lib/core/libcore.a "$FDN_LIB"
  -lncursesw -ltinfo -lpthread -lm -lunistring -lz -lpcre2-8 -lssl -lcrypto)
for h in mayhem/harnesses/tui/fuzz_*.c; do
  n=$(basename "$h" .c)
  eval "\$CC \$FUZZ_CFLAGS -std=gnu11 $TUI_DEFS $TUI_INCS -c \"\$h\" -o \"build-fuzz/\$n.o\""
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/$n.o" build-fuzz/lsan_off.o build-fuzz/resources_blob.o \
    "${TUI_LIBS[@]}" -o "/mayhem/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS build-fuzz/standalone_main.o "build-fuzz/$n.o" build-fuzz/lsan_off.o build-fuzz/resources_blob.o \
    "${TUI_LIBS[@]}" -o "/mayhem/$n-standalone"
done

# 2) Normal-flags build for the functional oracle: upstream's gmget CLI + mayhem/oracle.c, a
#    known-answer test of lib/core's URL/Gopher/Atom/unwrap code.
cmake -S . -B build-test "${CMAKE_COMMON[@]}" \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build build-test -j"$MAYHEM_JOBS" --target core the_Foundation gmget
make_resources "$SRC/build-test"
TFDN_LIB=$(find build-test/lib/the_Foundation -maxdepth 1 -name 'lib_Foundation*.a' | head -1)
TFDN_INC=$(dirname "$(find build-test/lib/the_Foundation -name config.h -path '*the_Foundation*' | head -1)")
$CC -O1 $COVERAGE_FLAGS "${DEFS[@]}" -Ilib/core/include -Ilib/the_Foundation/include -I"$TFDN_INC" -I"$(dirname "$TFDN_INC")" \
  mayhem/oracle.c build-test/resources_blob.c build-test/lib/core/libcore.a "$TFDN_LIB" -lssl -lcrypto -lz -lpcre2-8 -lunistring -lm -lpthread \
  -o build-test/lagrange_oracle

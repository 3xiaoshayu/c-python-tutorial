#!/bin/sh
# The C compiler that runs in the page: xcc (https://github.com/tyfkda/xcc, MIT licence) with
#   xcc.patch   messages worded like gcc's, the warnings that beginners need, 64-bit long and pointers, corrections
#   new/        files added to xcc: checks while compiling (diag.c) and while running (watch.c), what gcc works out
#               first in an expression (order.c); printf, scanf, mathematics and rand with the same results as on Linux
# Needs git, make, gcc, llvm-ar and python3.   sh build.sh [folder to build in]
# Writes ../static/cc/cc.wasm (the compiler) and ../static/cc/files.bin (headers and library).
set -e
here=$(cd "$(dirname "$0")" && pwd); work=${1:-$here/../tmp/xcc}; commit=f4f2af4; mkdir -p "$(dirname "$work")"
[ -d "$work/.git" ] || git clone -q https://github.com/tyfkda/xcc "$work"
cd "$work" && git checkout -q -f $commit && git clean -q -fdx
git apply "$here/xcc.patch" && cp -r "$here/new/." .
for f in acos acosh asin asinh atan atan2 atanh cos cosh exp fmod log log10 log2 pow round sin sinh tan tanh; do rm -f libsrc/math/$f.c; done
run() { "$@" >> build.log 2>&1 || { tail -20 build.log; exit 1; }; }
run make wcc -j2          # the compiler as a program for this computer
run make wcc-gen2 -j2     # and compiled by itself, for the page
run make -C libsrc CC="../wcc -m64 -fguard" AR=llvm-ar WCC_OBJ_DIR=obj/wcc64 WCC_LIB_DIR=../lib64 wcc-libs -j2
python3 "$here/pack.py" "$work" "$here/../static/cc"

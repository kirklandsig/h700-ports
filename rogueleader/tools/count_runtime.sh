#!/bin/bash
# count_runtime.sh <build folder>: the part of LLVM that records counts in the program itself, compiled for the handheld from LLVM's
# repository at the compiler's own version. (build.sh runs this for COUNT=1)
set -euo pipefail
. "$(dirname "$0")/common.sh"
build=$1; v=${CLANG:-}; out=$build/count-runtime; version=$("clang$v" -dumpversion); made="$version $(sum < "$build/sysroot/packages.txt")"
! is "$out/made" "$made" || exit 0
echo "LLVM $version's recorder of counts"
rm -rf "$out"; mkdir -p "$out/obj"
git -c advice.detachedHead=false clone -q --depth 1 --filter=blob:none --sparse --branch "llvmorg-$version" https://github.com/llvm/llvm-project.git "$out/llvm"
git -C "$out/llvm" sparse-checkout set compiler-rt/lib/profile compiler-rt/include
source=$out/llvm/compiler-rt
(cd "$out/obj" && "clang$v" --target=aarch64-linux-gnu --sysroot="$build/sysroot" -mcpu=cortex-a53 -O2 -fvisibility=hidden -ffile-prefix-map="$build"=. \
	-DCOMPILER_RT_HAS_{ATOMICS,FCNTL_LCK,FLOCK,UNAME}=1 -I"$source/include" -c "$source"/lib/profile/InstrProfiling*.{c,cpp})
"llvm-ar$v" rcs "$out/libprofile.a" "$out"/obj/*.o
echo "$made" > "$out/made"

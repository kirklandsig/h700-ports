#!/bin/bash
# compiler.sh <build folder> <where it goes>: the compiler and linker that the handheld makes the game's code with (maker/prepare.cpp): clang and
# lld 22.1.8 in one program, for its own processor only. Nothing else in the port needs it, and it changes only with the version:
# whoever builds the port can take make/llvm out of a release instead. It needs build.sh to have run once, clang 22 (CLANG=-22),
# 4 GB of disk space, 4 GB of free memory, and about six hours of processor time (40 minutes with ten threads).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=$(cd "$1" && pwd); to=$(readlink -f "$2"); v=${CLANG:-}; jobs=${JOBS:-$(nproc)}
. "$here/../tools/common.sh"
version=22.1.8 commit=ca7933e47d3a     # (the objects depend on it: kit.py)
want=922f1817a0df7b1489272d18134ee0087a8b068828f87ac63b9861b1a9965888
work=$build/llvm; sysroot=$build/sysroot; flags="-mcpu=cortex-a53 -mfix-cortex-a53-835769 -fno-pie -fno-pic -ffile-prefix-map=$work=. -fno-semantic-interposition"
mkdir -p "$work"
if ! is "$work/.from" $want; then
	fetch $want "$build/download/llvm" https://github.com/llvm/llvm-project/releases/download/llvmorg-$version/llvm-project-$version.src.tar.xz
	rm -rf "$work/src"; mkdir "$work/src"; tar -xf "$build/download/llvm" --strip-components=1 -C "$work/src" llvm-project-$version.src/{llvm,clang,lld,cmake,third-party,libunwind/include}
	echo $want > "$work/.from"
fi
# Of LLVM's many programs only these two, as one: the others are switched off by the names that their folders have.
off=()
for folder in "$work"/src/llvm/tools/*/ "$work"/src/clang/tools/*/; do
	case $folder in
	*/src/llvm/tools/llvm-driver/ | */src/llvm/tools/llvm-config/ | */src/llvm/tools/llvm-ar/ | */src/llvm/tools/llvm-shlib/ | */src/clang/tools/driver/) continue ;;
	*/src/llvm/*) kind=LLVM ;;
	*) kind=CLANG ;;
	esac
	name=$(basename "$folder" | tr 'a-z-' 'A-Z_'); off+=("-D${kind}_TOOL_${name}_BUILD=OFF")
done
program() { command -v "$1$v"; }
cmake -G Ninja -S "$work/src/llvm" -B "$work/b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 -DCMAKE_SYSROOT="$sysroot" \
	-DCMAKE_{C,ASM}_COMPILER="$(program clang)" -DCMAKE_CXX_COMPILER="$(program clang++)" -DCMAKE_{C,CXX,ASM}_COMPILER_TARGET=aarch64-linux-gnu -DCMAKE_{C,CXX}_FLAGS="$flags" \
	-DCMAKE_AR="$(program llvm-ar)" -DCMAKE_RANLIB="$(program llvm-ranlib)" -DCMAKE_NM="$(program llvm-nm)" \
	-DCMAKE_EXE_LINKER_FLAGS="--ld-path=$(program ld.lld) -no-pie -static-libstdc++ -static-libgcc -Wl,--fix-cortex-a53-843419 -Wl,--gc-sections -Wl,--icf=safe -Wl,--thinlto-jobs=$jobs" \
	-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER -DCMAKE_FIND_ROOT_PATH_MODE_{LIBRARY,INCLUDE,PACKAGE}=ONLY \
	-DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=AArch64 -DLLVM_{HOST,DEFAULT_TARGET}_TRIPLE=aarch64-linux-gnu -DLLVM_TOOL_LLVM_DRIVER_BUILD=ON -DLLVM_ENABLE_LTO=Thin -DLLVM_PARALLEL_LINK_JOBS=1 \
	-DLLVM_ENABLE_{ZLIB,ZSTD,LIBXML2,LIBEDIT,LIBPFM,PIC,PLUGINS,BINDINGS,OCAMLDOC,UNWIND_TABLES,ASSERTIONS,CRASH_OVERRIDES,BACKTRACES}=OFF -DLLVM_APPEND_VC_REV=OFF \
	-DLLVM_INCLUDE_{TESTS,BENCHMARKS,EXAMPLES,DOCS,UTILS}=OFF -DCLANG_INCLUDE_{TESTS,DOCS}=OFF -DCLANG_ENABLE_{STATIC_ANALYZER,OBJC_REWRITER}=OFF -DCLANG_PLUGIN_SUPPORT=OFF "${off[@]}" > "$work/cmake.log" ||
	{ tail -n 20 "$work/cmake.log"; exit 1; }
ninja -C "$work/b" -j "$jobs" llvm-driver
"llvm-strip$v" -o "$to" "$work/b/bin/llvm"
ls -la "$to"

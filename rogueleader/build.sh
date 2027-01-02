#!/bin/bash
# build.sh [counts]: builds the port of Star Wars Rogue Squadron II: Rogue Leader for the handheld into build/out. Nothing of the
# game is needed for it, and nothing of the game is in it: the handheld makes that part from the player's disc (maker/).
# Needs Linux (or WSL) on a PC, 1 GB of disk space and these packages:
#   sudo apt install git curl patch xz-utils python3 cmake ninja-build clang lld llvm g++
# With CLANG=-22 the programs clang-22, clang++-22, ld.lld-22 and so on are used, which is what the releases are built with.
# The counts are of what runs, recorded on the handheld; they make the program faster. Without a file it takes pgo/game.profdata,
# and "none" leaves them out. COUNT=1 builds the program that records them (BUILD.md).
# JOBS=4 limits how many files are compiled at once. LLVM=<file> puts the handheld's compiler with the rest (maker/compiler.sh, or make/llvm of a release).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); counts=${1:-$here/pgo/game.profdata}; v=${CLANG:-}
build=${BUILD:-$here/build}; starlet=${STARLET:-$here/../engine/starlet}; tree=$build/tree; red_two=$tree/red_two
. "$here/tools/common.sh"
case $build in *[[:space:]]*) echo "The path $build has a space in it, which the compilers' flags cannot hold. Put the repository elsewhere."; exit 1 ;; esac
for tool in git curl patch xz python3 cmake ninja "clang$v" "clang++$v" "ld.lld$v" "llvm-ar$v" "llvm-strip$v" "llvm-profdata$v"; do
	command -v "$tool" > /dev/null || { echo "Missing $tool. Install the packages named at the top of build.sh; CLANG=-18 uses clang-18 and so on."; exit 1; }
done
[ -d "$starlet/src/gx" ] && [ -f "$starlet/../SOURCES" ] || { echo "Starlet is not in $starlet. STARLET names its folder, engine/starlet of h700-ports."; exit 1; }
if [ "$counts" != none ]; then
	[ -f "$counts" ] || { echo "$counts is not there."; exit 1; }
	"llvm-profdata$v" show "$counts" > /dev/null 2>&1 || { echo "clang$v cannot read these counts, which are for clang 22. The program will be slower without them."; counts=none; }
fi

# What it is made of: the system's headers and libraries, the libraries' sources, red_two with Aurora and rcheevos, Starlet, and
# what is in src.
"$here/tools/sysroot.sh" "$build/sysroot" "$build/download"
mkdir -p "$tree/lib"
grep -v '^#' "$here/tools/libraries.txt" | while read -r name version want addresses; do
	from=$tree/lib/$name/.from
	! is "$from" "$want" || continue
	echo "$name $version"
	fetch "$want" "$build/download/$name" ${addresses//VERSION/$version}
	rm -rf "${tree:?}/lib/$name"; mkdir "$tree/lib/$name"; tar -xmf "$build/download/$name" --strip-components=1 -C "$tree/lib/$name"   # (as new: ninja goes by dates)
	echo "$want" > "$from"
done

commit=1b0a45dd6dee8ed26db2708aaaa1e9dc1a8cb366   # v1.5.5
key=$commit.$(cat "$here/patches/red_two.patch" "$here/patches/aurora.patch" | sum)
if ! is "$red_two/.prepared" "$key"; then
	echo "red_two 1.5.5"
	[ -d "$red_two/.git" ] || git init -q "$red_two"
	git -C "$red_two" cat-file -e "$commit^{commit}" 2> /dev/null || git -C "$red_two" fetch -q --depth 1 https://github.com/gminustwo/red_two.git $commit
	git -C "$red_two" checkout -q --force --detach $commit; git -C "$red_two" clean -qfd
	git -C "$red_two" submodule update -q --init --force --depth 1; git -C "$red_two" submodule foreach -q "git clean -qfd"
	for p in "$red_two"/patches/aurora/*.patch "$here/patches/aurora.patch"; do git -C "$red_two/extern/aurora" apply --whitespace=nowarn "$p"; done
	git -C "$red_two" apply --whitespace=nowarn "$here/patches/red_two.patch"
	ln -sfn red_two/extern/aurora "$tree/aurora"
	echo "$key" > "$red_two/.prepared"
fi
key=$(cd "$starlet" && find include src -type f | LC_ALL=C sort | xargs cat "$here/patches/starlet.patch" | sum)
if ! is "$tree/starlet/.prepared" "$key"; then
	echo "Starlet"
	rm -rf "$tree/starlet"; mkdir "$tree/starlet"; cp -r "$starlet/include" "$starlet/src" "$starlet/LICENSE" "$tree/starlet/"
	patch -s -p1 -F0 -d "$tree/starlet" < "$here/patches/starlet.patch"
	echo "$key" > "$tree/starlet/.prepared"
fi
rm -rf "$tree/src" "$tree/maker"; cp -Rp "$here/src" "$here/maker" "$tree/"

if [ "$counts" = none ]; then rm -f "$build/counts.profdata"; else cmp -s "$counts" "$build/counts.profdata" || cp "$counts" "$build/counts.profdata"; fi
[ "${COUNT:-}" != 1 ] || "$here/tools/count_runtime.sh" "$build"

# SDL has its own build. Sound through ALSA and pads through udev, both looked for when the program runs; the picture goes to the
# screen without it (src/screen.cpp).
key=$({ "clang$v" --version; cat "$build/sysroot/packages.txt" "$tree/lib/sdl/.from"; } | sum)
is "$build/sdl/.made-with" "$key" || rm -rf "$build/sdl"   # (CMake cannot change these in a folder that it knows)
export PKG_CONFIG_LIBDIR=$build/sysroot/usr/lib/aarch64-linux-gnu/pkgconfig PKG_CONFIG_SYSROOT_DIR=$build/sysroot
off=(-DSDL_{X11,WAYLAND,KMSDRM,VULKAN,OPENGL,OPENGLES,GPU,PIPEWIRE,PULSEAUDIO,JACK,SNDIO,DBUS,IBUS,LIBURING,HIDAPI_LIBUSB,SHARED,TESTS,EXAMPLES,INSTALL}=OFF)
cmake -S "$tree/lib/sdl" -B "$build/sdl" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
	-DCMAKE_SYSROOT="$build/sysroot" -DCMAKE_C_COMPILER="clang$v" -DCMAKE_C_COMPILER_TARGET=aarch64-linux-gnu \
	-DCMAKE_C_FLAGS="-mcpu=cortex-a53 -mfix-cortex-a53-835769 -ffile-prefix-map=$build=." -DCMAKE_EXE_LINKER_FLAGS="--ld-path=$(command -v "ld.lld$v")" \
	-DCMAKE_FIND_ROOT_PATH_MODE_{LIBRARY,INCLUDE,PACKAGE}=ONLY -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
	-DSDL_STATIC=ON -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_{ALSA,ALSA_SHARED,LIBUDEV}=ON "${off[@]}" > "$build/sdl.log" || { tail -n 20 "$build/sdl.log"; exit 1; }
echo "$key" > "$build/sdl/.made-with"
cmake --build "$build/sdl" --target SDL3-static ${JOBS:+--parallel "$JOBS"} > "$build/sdl.log" || { tail -n 20 "$build/sdl.log"; exit 1; }

python3 -I "$here/tools/licenses.py" "$tree" "$build/sysroot" "$starlet/../SOURCES" "$build/out/licenses"
python3 -I "$here/build.py" "$build"
kind=; [ "${COUNT:-}" != 1 ] || kind=.count     # (each program has a kit of its own: the game's code is linked for it)
CLANG=$v python3 -I "$tree/maker/kit.py" "$build" "$build/out/red_two$kind.symbols" "$build/out/make$kind" ${LLVM:+"$LLVM"}
echo "done: $build/out"

#!/bin/bash
# on_pc.sh <disc image>: makes the game's part of the port on this PC, into build/out/made, as the handheld does from the same disc. It saves
# the handheld seven minutes, and shows what its objects should be: with SAVE=1 that is noted in objects.txt, and every handheld compares.
# What it makes is the game's: it stays in build/ and on your own card. It needs build.sh to have run, and the same clang as the handheld has (22.1.8).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=${BUILD:-$here/../build}; build=$(cd "$build" && pwd); v=${CLANG:-}; disc=${1:-}
[ -f "$disc" ] || { echo "usage: on_pc.sh <disc image>"; exit 1; }
version=$(sed -n 's/^version=\([0-9.]*\).*/\1/p' "$here/compiler.sh")
"clang$v" --version | grep -qF "version $version" || { echo "This needs clang $version (CLANG=-22)."; exit 1; }
# (the two are called by other names here: clang++ and ld.lld)
PREPARE_COMPILER=$(readlink -f "$(command -v "clang$v")") PREPARE_LINKER=$(readlink -f "$(command -v "ld.lld$v")") "$build/out/prepare.pc" "$disc" "$build/out/make" "$build/out/made"
[ "${SAVE:-}" = 1 ] || exit 0
[ ! -e "$build/out/make/objects.txt" ] || { echo "objects.txt is right as it is."; exit 0; }
cp "$build/out/made/objects/list" "$here/objects.txt"
echo "objects.txt: $(($(wc -l < "$here/objects.txt") - 1)) objects. Run build.sh once more: it puts the list with the rest."

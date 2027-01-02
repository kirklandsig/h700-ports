#!/bin/bash
# run.sh [test ...]: runs what this port does by hand and what it stands for on the same random input, and compares every bit.
#   read                    Starlet's reader for small draws (patches/starlet.patch) and its general one
#   stream                  the command stream after a command that cannot be read (src/stream.h), cut into batches at every place
#   pair land grid reverb   functions of the game (src/pair.cpp and so on) and their translation
#   loaded                  whether code that the game loads is known again (interp.cpp in patches/red_two.patch)
#   dsp <dsp.bin>           the sound mixer and red_two's; the file: see dsp_test.cpp
# Without a name the first two, and with DISC=<disc image> the next five as well: those need the game's code, which maker/prepare.cpp translates.
# It tests the objects that build.sh has made, and needs its CLANG and BUILD, and qemu-user-static.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=${BUILD:-$here/../../build}; v=${CLANG:-}; build=$(cd "$build" && pwd); out=$build/tests; src=../obj/src
mkdir -p "$out"; cd "$build/tree"; game=$out/game      # (the game's: it stays in build/)
target="--target=aarch64-linux-gnu --sysroot=../sysroot -mcpu=cortex-a53"
compile() {   # <source> <object> [options]
	"clang++$v" $target -O3 -DNDEBUG -fno-pie -fno-math-errno -std=gnu++20 -ffp-contract=off -fno-strict-aliasing -DR2_NO_TRACE=1 -D_GLIBCXX_GTHREAD_USE_WEAK=0 \
		-I"$here" -Isrc/stand-ins -Ired_two/src/runtime -Ired_two/src/runtime/hw -I"$game" -Istarlet/include -c "$1" -o "$out/$2.o" "${@:3}"
}
translated() {
	! cmp -s ../out/make/version "$game/done" || return 0
	[ -f "${DISC:-}" ] || { echo "This test needs DISC=<disc image>."; exit 1; }
	rm -rf "$game"; mkdir "$game"; PREPARE_SOURCE=$game ../out/prepare.pc "$DISC" ../out/make "$out/made" && cp ../out/make/version "$game/done"
}
originals() {   # <object> <address ...>: these functions of the game as translated
	translated
	{
		echo '#include "funcs.h"'; echo 'namespace rt::GSWE64 {'
		for f in "${@:2}"; do awk "/^void f_$f(_orig)?\(Ctx/{p=1} p{print} p&&/^}/{exit}" "$game"/code_*.cpp; done
		echo '}'
	} > "$out/$1.cpp"
	compile "$out/$1.cpp" "$1"
}
run() {   # <test> <argument, or "" for none> <objects>
	compile "$here/$1_test.cpp" "$1_test"
	"clang++$v" $target --ld-path="$(command -v "ld.lld$v")" -static "$out/$1_test.o" "${@:3}" -lpthread -o "$out/$1_test"
	echo "== $1"; qemu-aarch64-static "$out/$1_test" ${2:+"$2"}
}
[ $# -gt 0 ] || { set -- read stream; [ -z "${DISC:-}" ] || set -- "$@" pair land grid reverb loaded; }
while [ $# -gt 0 ]; do
	case $1 in
	pair) originals pair_was 7FC8F9F0 7FC90610; run pair "" "$out/pair_was.o" $src/pair.cpp.o ;;
	land) originals land_was 7FCC33C4 7FCC3494 7FCC37DC; run land 20000 "$out/land_was.o" $src/land.cpp.o ;;
	grid) originals grid_was 7FC90A9C 7FC90D50 7FCC6E48 7FCC71AC 7FCC7390 7FCC89A0 7FCC8CA4; run grid "" "$out/grid_was.o" $src/land_grid.cpp.o ;;
	reverb) originals reverb_was 80026E50 80026EA4 80026F40 8002740C 8002759C 80027AA8; run reverb "$game/main.dol" "$out/reverb_was.o" $src/reverb.cpp.o ;;
	read) run read "" ../obj/starlet/src/gx/*.o ;;
	stream) run stream "" ../obj/starlet/src/gx/*.o ;;
	loaded) translated; compile "$game/loaded.cpp" loaded -Isrc -DR2_MAKER=1; run loaded "$game/loaded.bin" "$out/loaded.o" -Wl,--unresolved-symbols=ignore-all ;;
	dsp) compile red_two/src/runtime/hw/musyx_dsp.cpp dsp_was -Dmusyx{DspMail=oldDspMail,DiscreteBlock=oldDiscreteBlock,SaveState=oldSaveState,LoadState=oldLoadState,DspStats=oldDspStats}
		run dsp "$2" "$out/dsp_was.o" $src/musyx_dsp.cpp.o; shift ;;
	*) sed -n '2,8s/^# \?//p' "$here/run.sh"; exit 1 ;;
	esac
	shift
done

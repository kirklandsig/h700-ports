#!/bin/bash
# maker.sh <disc image>: what maker/prepare.cpp does when things go wrong: files that are damaged or missing, a compiler that is ended, a full
# card, and being stopped at any moment. In the end <made>/game has to be what an undisturbed run makes, and nobody may be left behind.
# It needs a finished build (build.sh), its CLANG (22) and BUILD, and five minutes.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=${BUILD:-$here/../../build}; build=$(cd "$build" && pwd); v=${CLANG:-}; disc=$(readlink -f "$1"); bad=0
W=$build/tests/maker; rm -rf "$W"; mkdir -p "$W"; cd "$W" || exit 1
cp -r "$build/out/make" make; prepare=$build/out/prepare.pc
# (the PC's compiler; with $W/end in place it is ended once)
printf '#!/bin/bash\n[ ! -e %q ] || { rm %q; kill -9 $$; }\nexec %q "$@"\n' "$W/end" "$W/end" "$(readlink -f "$(command -v "clang$v")")" > clang; chmod +x clang
export PREPARE_COMPILER=$W/clang PREPARE_LINKER; PREPARE_LINKER=$(readlink -f "$(command -v "ld.lld$v")")
run() { "$prepare" "$disc" make made > log.txt 2>&1; code=$?; }
ok() { if [ "$2" = "$3" ]; then echo "ok    $1: $2"; else echo "FAIL  $1: $2, expected $3"; tail -n 3 log.txt; bad=1; fi; }
good() { ok "$1" "$code $(sed -n 's/^\([0-9]*\) of 98 pieces.*/\1/p' log.txt) $(cmp made/game whole/game && echo right)" "0 $2 right"; }      # <what> <pieces made>
spoil() { printf '\377\001\377' | dd of="$1" bs=1 seek="${2:-5000}" conv=notrunc status=none; }
stale() { rm -f made/version; }                          # (so that it looks at everything)
left() { pgrep -f "^$prepare .*make made|clang.* -o made/objects" | wc -l; }      # (compilers and makers that still run)
run; cp -r made whole; ok "an undisturbed run" "$code $(ls made/objects/*.o | wc -l) $(ls made | tr '\n' ' ')" "0 98 game objects version "
run; ok "once more: nothing to do" "$code $(cat log.txt)" "0 prepare done"
stale; spoil made/game; run; good "the game's file is damaged" 0
rm made/game; run; good "it is missing" 0
head -c 1000000 whole/game > made/game; run; good "it is cut short" 0
stale; spoil made/objects/code_007.o; truncate -s 3000 made/objects/code_011.o; rm made/objects/loaded.o; : > made/objects/table.o; run; good "four pieces: damaged, cut short, missing, empty" 4
stale; cp made/objects/code_001.o made/objects/code_002.o; run; good "one in the place of another" 1
stale; : > made/objects/code_003.new; : > made/objects/code_003.o-1234.new.tmp; : > made/game.new.tmp77; run; good "what a stopped run left" 0; ok "  is gone" "$(ls made made/objects | grep -c 'new\|tmp')" 0
stale; rm made/objects/code_02?.o; : > end; run; good "a compiler that is ended" 10; ok "  said so" "$(grep -c "attempt 1 failed (signal 9)" log.txt)" 1
# without the sums of the pieces (somebody's own build)
mv make kit; cp -r kit make; rm make/objects.txt make/files.txt; (cd make; "$prepare" sums . $(find . -type f | sed 's#^\./##' | LC_ALL=C sort) > ../files.txt); mv files.txt make/; rm -rf made; run; good "no list of sums: its own" 98
stale; spoil made/objects/code_030.o; run; good "  then a damaged piece" 1
rm -rf make; mv kit make
# the kit
spoil make/config/registers.txt 100; stale; run; ok "a damaged file of the kit" "$code $(cat log.txt)" '1 make/config/registers.txt is missing or damaged. Copy the folder "make" from the download again.'
cp "$build/out/make/config/registers.txt" make/config/; mv make/include/gen.h .; run; ok "a missing one" "$code $(cat log.txt)" '1 make/include/gen.h is missing or damaged. Copy the folder "make" from the download again.'
mv gen.h make/include/; mv make/files.txt .; run; ok "without its list" "$code $(cat log.txt)" '1 The folder "make" is not complete. Copy it from the download again.'; mv files.txt make/; run; good "  the kit is whole again" 0
# stopped after the translation, then the C++ is damaged
halfway() { stale; rm -f made/objects/code_0[0-4]?.o log.txt; "$prepare" "$disc" make made > log.txt 2>&1 & p=$!; until grep -q "^prepare 7[0-9]" log.txt 2> /dev/null; do sleep .05; done; kill -9 $p; wait $p 2> /dev/null; sleep .3; }
halfway; ok "stopped while it compiles: nobody is left" "$(left)" 0; n=$(ls made/objects/*.o | wc -l); run; good "  the next one goes on" $((98 - n)); ok "  without a new translation" "$(grep -c "C++ took" log.txt)" 0
halfway; for f in made/source/code_04?.z; do spoil "$f" 300; done; run; ok "damaged C++" "$code $(tail -n 1 log.txt)" "1 The prepared code is damaged. Start the game once more."; n=$(ls made/objects/*.o | wc -l); run; good "  and once more" $((98 - n))
halfway; rm made/source/funcs.h; n=$(ls made/objects/*.o | wc -l); run; good "a missing header" $((98 - n)); ok "  a new translation" "$(grep -c "C++ took" log.txt)" 1
# stopped at any moment, again and again
rm -rf made; stops=0; for k in $(seq 1 24); do
	"$prepare" "$disc" make made > log.txt 2>&1 & p=$!; sleep "$((RANDOM % 9)).$((RANDOM % 10))"; if kill -9 $p 2> /dev/null; then stops=$((stops + 1)); fi; wait $p 2> /dev/null; sleep .1; [ "$(left)" = 0 ] || { echo "FAIL  somebody is left"; bad=1; }
done; run; ok "stopped $stops times" "$code $(cmp made/game whole/game && echo right)" "0 right"
# its launcher is ended
stale; rm -f made/objects/code_0[0-4]?.o log.txt; bash -c '"$0" "$1" make made $$ > log.txt 2>&1 & wait' "$prepare" "$disc" & p=$!; until grep -q "^prepare 7" log.txt 2> /dev/null; do sleep .1; done; ok "its launcher is ended: before" "$(($(left) > 0))" 1; kill -9 $p; wait $p 2> /dev/null; sleep .3; ok "  after" "$(left)" 0
run; ok "  the next one" "$code $(cmp made/game whole/game && echo right)" "0 right"
# a card that is full before, one that fills up meanwhile, and then room
if unshare -rm true 2> /dev/null; then
	unshare -rm bash -c 'try() { "$prepare" "$disc" make card/made > log.txt 2>&1; echo $? >> code; tail -n 1 log.txt >> said; }
		prepare=$0 disc=$1; : > code; : > said; mkdir -p card; mount -t tmpfs -o size=200m tmpfs card; mkdir card/made
		head -c 180M /dev/zero > card/other; try; head -c 120M /dev/zero > card/other; (until [ -e card/made/objects/code_050.o ]; do sleep .05; done; head -c 100M /dev/zero >> card/other) 2> /dev/null & try; wait; rm card/other; try
		cmp card/made/game whole/game && echo right >> code' "$prepare" "$disc"
	ok "a full card, one that fills up, then room" "$(tr '\n' ' ' < code)" "1 1 0 right "; sed 's/.*/      (&)/' said
fi
head -c 3000000 "$disc" > half.iso; rm -rf made; "$prepare" half.iso make made > log.txt 2>&1; ok "half a disc image" $? 1; echo "      ($(tail -n 1 log.txt))"
cd "$build" || exit 1; rm -rf "$W"; [ $bad = 0 ] && echo "ALL AS EXPECTED" || echo "LOOK AT THE ABOVE"; exit $bad

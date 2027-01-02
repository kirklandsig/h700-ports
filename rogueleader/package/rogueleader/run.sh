#!/bin/bash
# run.sh: starts Rogue Leader from this folder. The launchers call it; what is special to a firmware (clocks, the menu, the
# way to quit) is theirs. The first start makes the game's own code from the player's disc image.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
here=$(pwd -P)
export PYTHONDONTWRITEBYTECODE=1
running() { local job; for job in $(jobs -pr); do [ "$job" != "$1" ] || return 0; done; return 1; }
trap '! running $! || kill $!; exit 143' HUP INT TERM    # (a request to quit ends the preparation and the messages as well)
fail() { python3 screen.py wait 60 "Rogue Leader could not start" "$1

Press a button to go back." & wait $!; exit 1; }
# What the game says: the first lines and the last ones. In between nothing is written, as the card could hold the game up.
# (mawk reads ahead, and would hear of everything late)
awk=(awk); case $(awk -W version 2>/dev/null < /dev/null) in mawk*) awk+=(-W interactive);; esac
ready=/tmp/rogueleader.$$.ready
short_log() {
	exec 8>&- 9>&-    # (the locks are the game's)
	"${awk[@]}" -v ready=$ready '/ renderer up/ { print > ready; close(ready) }
		NR <= 300 { print; fflush(); next } { late[NR % 300] = $0 }
		END { from = NR - 299 > 301 ? NR - 299 : 301; if (from > 301) print "[...]"; for (; from <= NR; from++) print late[from % 300] }'
	cat > /dev/null    # (should that fail, the game still has somebody to talk to)
}

# (one at a time: a second one would write into the files of the first. It says so in the log only, as the screen is the first one's.)
exec 8>> /tmp/rogueleader.lock
! command -v flock > /dev/null || flock -n 8 || { echo "Rogue Leader is running already."; exit 1; }
disc=$(python3 disc.py . ..) || fail "$disc"
mkdir -p data cache || fail "Its folder cannot be written to: $here"
# The game's own code is not in this port. This handheld makes it from the disc image, with the compiler in make: once, and again in
# part when a new version of the port needs that, or when the port finds it damaged (it removes made/version then). It goes on where it
# was interrupted.
if ! cmp -s make/version made/version || [ ! -s made/game ]; then
	mkdir -p made && : > made/log.txt && chmod +x make/prepare make/llvm 2>/dev/null || fail "There is no free space on the SD card, or the folder \"make\" is not complete."
	python3 screen.py steps made/log.txt $$ "Preparing Rogue Leader" "The first start makes the game's program from your disc image. This takes about eight minutes and happens once: keep the handheld on.

If it is interrupted, the next start goes on from there." 8>&- 9>&- &
	# (it ends with this script, and has the lock for as long as it writes)
	make/prepare "$disc" make made $$ > made/log.txt 2>&1 9>&- &
	wait $!; code=$?
	grep -v '^prepare [0-9]' made/log.txt
	[ $code = 0 ] || fail "$(grep -v '^prepare [0-9]' made/log.txt | tail -n 1)"
fi
# What a new installation starts with; the player changes it in the game (Select).
[ -s data/settings.ini ] || printf '%s\n' skip_logos=1 skip_cutscenes=1 fast_disc=1 > data/settings.ini ||
	fail "There is no free space on the SD card."
# Which pixel programs the game needs comes with it, and it adds to its own copy. A new version brings a new list.
if [ ! -s cache/programs.list ] || ! cmp -s programs.list cache/shipped.list; then
	cp programs.list cache/programs.list && cp programs.list cache/shipped.list || fail "There is no free space on the SD card."
fi
# The finished programs are kept in cache, each in a file: more than a thousand. While they are made the screen says so, and how far
# it is: of the list's lines about 28 in 100 end as a file there.
rm -f /tmp/rogueleader.*.ready
preparing="Now the game's graphics are prepared for this handheld. This takes a few minutes and happens once: keep the handheld on."
[ -s cache/packed.bin ] || [ "$(ls cache | wc -l)" -gt 1000 ] || python3 screen.py show "Preparing Rogue Leader" "$preparing"
whole=$((28 * $(wc -l < programs.list) / 100))
python3 screen.py until $ready $$ "Preparing Rogue Leader" "$preparing" cache $whole 8>&- 9>&- &

export HOME="$here/data" XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/var/run}" R2_CACHE_DIR="$here/cache/"
export R2_LOG_STDERR=1 R2_AUDIO_MS=100 R2_PERF_SECS=30 H700_LONG_BOOT=1
# (what this version does not have, or has in a way of its own)
export R2_SET='ubershaders=0;precompile_shaders=1;custom_textures=0;prefetch_textures=0;tile_menus=0;check_updates=0;discord_presence=0'
SDL_GAMECONTROLLERCONFIG=$(python3 pad.py --steer-with-pad)
export SDL_GAMECONTROLLERCONFIG
chmod +x red_two 2>/dev/null
# (should memory run out, the kernel is to end the game and nothing else)
echo 1000 > /proc/self/oom_score_adj 2>/dev/null
exec ./red_two --play --disc "$disc" --data "$here/data" > >(short_log) 2>&1

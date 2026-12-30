#!/bin/bash
set -e
set -o pipefail
ulimit -c 0
cd "$(dirname "$0")"
D=$(pwd -P)
[[ "$D" == /userdata/h700-ports/rogue-leader ]]
exec > "$D/launch.log" 2>&1
exec 8> "$D/start.lock"
flock -n 8 || exit 3
! pidof red_two halo halo3_probe galaxy.aarch64 pocket-native nsmbw brawl h2arm >/dev/null || exit 3
I=/userdata/h700-ports/common
test -s "$I/exit_combo.py"
[[ $(df -k /userdata |tail -1|awk '{print $4}') -gt 380000 ]]
export PYTHONDONTWRITEBYTECODE=1
restore_menu=0
B="$D"
test -s "$B/game.ciso" && test -f "$B/libX11.so.6" && test -x red_two
test ! -L data && test ! -L cache || exit 5
mkdir -p data cache
. "$I/h700.sh"
set -o pipefail
SDL_GAMECONTROLLERCONFIG=$(python3 "$I/sdl_mapping.py" | python3 ./cubexx_pad.py)
export SDL_GAMECONTROLLERCONFIG
finish(){
    set +e
    trap - EXIT HUP INT TERM
    if pidof red_two >/dev/null; then return; fi
    if [[ $restore_menu == 1 ]] && ! pidof emulationstation >/dev/null; then
        env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/userdata/system \
            start-stop-daemon -S -b -m -p /tmp/es_start.pid --startas /bin/sh -- -c \
            "/etc/init.d/S31emulationstation start > /tmp/es_start.log 2>&1"
    fi
    [[ $restore_menu == 1 ]] || return 0
    for i in {1..30}; do pidof emulationstation >/dev/null && break; sleep 1; done
    pidof emulationstation >/dev/null && echo "Menu restored"
}
trap finish EXIT
trap 'exit 143' TERM INT HUP
if pidof emulationstation >/dev/null;then
    restore_menu=1
    /etc/init.d/S31emulationstation stop >/dev/null 2>&1 || true
    for i in {1..40};do pidof emulationstation >/dev/null || break;sleep .2;done
    ! pidof emulationstation >/dev/null || exit 4
    sleep 1
fi
[[ $(awk '/MemAvailable/ {print $2}' /proc/meminfo) -gt 400000 ]]
(
  set +e
  export XDG_RUNTIME_DIR=/var/run HOME="$D/data" LD_LIBRARY_PATH="$B"
  export R2_BACKGROUND=1 R2_BG_PADS=1 R2_LOG_STDERR=1 R2_CACHE_DIR="$D/cache/" R2_WINDOW=720x720 R2_BACKEND=opengles
  export SDL_VIDEO_DRIVER=offscreen SDL_VIDEODRIVER=offscreen AURORA_FBDEV=1
  export H700_THREADED=1 R2_GX_THREAD=1 H700_LONG_BOOT=1
  export H700_PLACEMENT=1 H700_STREAMS=2 H700_CLIP=1 H700_FACE=1
  export H700_WATCH=1 H700_EFB_PERCENT=65 H700_TILE_RANGE=30 H700_DETAIL_PX=8
  export H700_GL_PROGRAMS=1 R2_AUDIO_MS=100 R2_PERF_SECS=5
  export R2_SET='ubershaders=0;skip_logos=1;fast_disc=1;skip_cutscenes=1;check_updates=0;discord_presence=0;custom_textures=0;prefetch_textures=0;tile_menus=0;precompile_shaders=0'
  unset R2_LAB_BATTLE R2_INPUT R2_GX_LOG R2_PAD_LOG R2_HEADLESS H700_STUDY H700_WATCH_ALL
  h700_run "Rogue Leader" ./red_two --play --disc "$B/game.ciso" --data "$D/data"
)

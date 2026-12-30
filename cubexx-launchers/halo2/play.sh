#!/bin/bash
set -e
set -o pipefail
ulimit -c 0
cd "$(dirname "$0")"
D=$(pwd -P)
[[ "$D" == /userdata/h700-ports/halo2 ]]
exec > "$D/launch.log" 2>&1
exec 8> "$D/start.lock"
flock -n 8 || exit 3
! pidof red_two halo halo3_probe galaxy.aarch64 pocket-native nsmbw brawl h2arm >/dev/null || exit 3
I=/userdata/h700-ports/common
test -s "$I/exit_combo.py"
[[ $(df -k /userdata |tail -1|awk '{print $4}') -gt 380000 ]]
export PYTHONDONTWRITEBYTECODE=1
restore_menu=0
disc="$D/disc"
cache="$D"
test -s "$D/defaults.dat"
test -x h2arm
test -x child.sh
test -s "$disc/default.xbe"
for map in mainmenu 00a_introduction 01a_tutorial 01b_spacestation shared single_player_shared;do
    test -s "$disc/maps/$map.map"
done
for item in cache-n/cache00{2,3}.map cache-z/cache00{0,1}.map cache-z/fonts/font_table.txt;do
    [[ -s "$cache/$item" && $(realpath "$cache/$item") = "$cache/$item" ]]
done
[[ $(stat -f -c %T /tmp) = tmpfs && $(df -k /tmp|tail -1|awk '{print $4}') -gt 330000 ]]
. "$I/h700.sh"
SDL_GAMECONTROLLERCONFIG=$(python3 "$I/sdl_mapping.py")
HALO2_PORT_GAMEPAD_MAP=$(echo "$SDL_GAMECONTROLLERCONFIG" | python3 cubexx_pad.py)
[[ -n "$HALO2_PORT_GAMEPAD_MAP" ]]
export SDL_GAMECONTROLLERCONFIG HALO2_PORT_GAMEPAD_MAP
S="$D/player"
[[ ! -L $S ]]
mkdir -p "$S"
[[ $(realpath "$S") = "$S" ]]
for sub in profile z settings;do [[ ! -L "$S/$sub" ]];done
mkdir -p "$S/profile" "$S/settings" "$S/z"
if [[ ! -e "$S/z/preferences.dat" ]];then
    test ! -L "$S/z/preferences.dat"
    cp -n "$D/defaults.dat" "$S/z/preferences.dat"
    cmp "$D/defaults.dat" "$S/z/preferences.dat"
fi
for n in savegame0.bin savegame1.bin;do
    # A fresh private cache. Never seed a player from the automated run.
    if [[ ! -e "$S/settings/$n" ]];then
        [[ ! -L "$S/settings/$n" ]]
        truncate -s 4239360 "$S/settings/$n"
    fi
    [[ -f "$S/settings/$n" && ! -L "$S/settings/$n" ]]
done
T=$(mktemp -d /tmp/h2-local.XXXXXX)
finish(){
    set +e
    trap - EXIT HUP INT TERM
    if pidof h2arm >/dev/null;then return;fi
    if [[ $T =~ ^/tmp/h2-local\.[a-zA-Z0-9]{6}$ && ! -L $T && ! -L $T/map-cache ]];then
        # The first launch can replace a symlink by creating a new cache file.
        # Release only its private copies under this invocation's tmpfs directory.
        if [[ -d "$T/z" && ! -L "$T/z" ]];then
            for n in z/cache00{0,1}.map map-cache/cache00{2,3}.map;do
                if [[ ! -L "$T/$n" && -f "$T/$n" && $(realpath "$T/$n") = "$T/$n" && $(stat -c %h "$T/$n") = 1 ]];then
                    echo "Releasing temporary copy $n"
                    unlink "$T/$n"
                fi
            done
        fi
        if [[ -f "$T/quit.request" && ! -L "$T/quit.request" ]];then unlink "$T/quit.request";fi
        for n in cache002.map cache003.map savegame0.bin savegame1.bin sgf;do
            if [[ -L "$T/map-cache/$n" ]];then unlink "$T/map-cache/$n";fi
        done
        for n in cache004.map cache005.map;do
            if [[ -f "$T/map-cache/$n" && ! -L "$T/map-cache/$n" ]];then unlink "$T/map-cache/$n";fi
        done
        if [[ -d "$T/z" && ! -L "$T/z" ]];then
            for n in cache000.map cache001.map fonts preferences.dat;do
                if [[ -L "$T/z/$n" ]];then unlink "$T/z/$n";fi
            done
            rmdir "$T/z" 2>/dev/null
        fi
        if [[ -f "$T/z/preferences.dat" && ! -L "$T/z/preferences.dat" ]];then
            # A rename may have replaced the symlink with a real file.
            if cp -n "$T/z/preferences.dat" "$S/z/prefs-${T##*.}.dat";then
                cmp "$T/z/preferences.dat" "$S/z/prefs-${T##*.}.dat" && echo "Retained settings for inspection"
            fi
        fi
        rmdir "$T/map-cache" "$T" 2>/dev/null
    fi
    if [[ $restore_menu == 1 ]] && ! pidof emulationstation >/dev/null;then
        env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin HOME=/userdata/system \
            start-stop-daemon -S -b -m -p /tmp/es_start.pid --startas /bin/sh -- -c \
            "/etc/init.d/S31emulationstation start > /tmp/es_start.log 2>&1"
    fi
    [[ $restore_menu == 1 ]] || return 0
    for i in {1..30};do pidof emulationstation >/dev/null && break;sleep 1;done
    pidof emulationstation >/dev/null && echo "Menu restored"
}
trap finish EXIT
trap 'exit 143' HUP INT TERM
mkdir "$T/map-cache" "$T/z"
[[ ! -L "$S/settings/sgf" ]]
mkdir -p "$S/settings/sgf"
for n in savegame0.bin savegame1.bin sgf;do ln -s "$S/settings/$n" "$T/map-cache/$n";done
for n in cache002.map cache003.map;do ln -s "$cache/cache-n/$n" "$T/map-cache/$n";done
for n in cache004.map cache005.map;do truncate -s 293601280 "$T/map-cache/$n";done
for n in cache000.map cache001.map;do
    ln -s "$cache/cache-z/$n" "$T/z/$n"
    [[ $(realpath "$T/z/$n") = "$cache/cache-z/$n" ]]
done
if [[ ! -e "$S/z/fonts" && ! -L "$S/z/fonts" ]];then cp -R "$cache/cache-z/fonts" "$S/z/";fi
[[ -s "$S/z/fonts/font_table.txt" && ! -L "$S/z/fonts" && ! -L "$S/z/preferences.dat" && ! -L "$S/settings/sgf" ]]
ln -s "$S/z/fonts" "$T/z/fonts"
ln -s "$S/z/preferences.dat" "$T/z/preferences.dat"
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
    unset H700_STUDY HALO2_PORT_GAMEPAD_SCRIPT H2_ARMORY_PAD H2_CAPTURE HALO2_PORT_VISIBILITY_LOG H2_STAGES SDL_VIDEODRIVER
    export HALO2_CUBEXX_QUIT="$T/quit.request"
    export HOME="$S" TMPDIR="$T" XDG_RUNTIME_DIR=/var/run
    export HALO2_PORT_DRIVE_D="$disc" HALO2_PORT_ROOT="$S/profile" HALO2_PORT_DRIVE_Z="$T/z"
    export HALO2_PORT_DRIVE_N="$T/map-cache" H2_MAP_PAGES=1 HALO2_PORT_RASTER_THREADS=1
    export HALO2_CUBEXX_VIDEO=1 HALO2_PORT_GAMEPADS=1 HALO2_PORT_WINDOW=1 HALO2_PORT_WINDOW_CAPTURE=0 SDL_AUDIODRIVER=dummy
    export HALO2_PORT_VULKAN_BUSY_OWN=2 H2_GPU=1 H2_QUEUE=1 H2_DIRECT=1 H2_THREE_QUARTERS=1
    export H2_NATIVE_DISPLAY=1 H2_SCOPED=1 H2_MEDIUM=1 H2_DEFER_VIS=1 H2_FIXED_W=1
    export H2_VERTEX_VIEW=1 H2_CLIP_W=1 H2_INDEXED=1 H2_PERSISTENT=1 H2_COPY_MAPPED=1
    export H2_FENCE_GROUPS=1 H2_DRAW_FBO=1 H2_PARAM_STREAM=1
    export HALO2_PORT_SOUND_OUTPUT=auto HALO2_PORT_SOUND_CHANNELS=2 HALO2_PORT_SOUND_TICK_MS=3
    export PULSE_SERVER=unix:/var/run/pulse/native H2_AUDIO_COMBINE=1
    export HALO2_PORT_SOUND_MUSIC_LIBRARY="$D/libavcodec.so.58"
    h700_run 'Halo 2' ./child.sh
)

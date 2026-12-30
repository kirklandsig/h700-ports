#!/bin/bash
# The common exit chord sends TERM to this supervisor, giving the game
# time to close its files before the menu takes the framebuffer back.
set -eu
D=$(pwd -P)
[[ "$D" = /userdata/h700-ports/halo2 ]]
child=
stop_game(){
    trap '' INT TERM HUP
    if [[ -n "$child" && $(readlink "/proc/$child/exe") = "$D/h2arm" ]]; then
        if [[ "$TMPDIR" =~ ^/tmp/h2-local\.[a-zA-Z0-9]{6}$ && ! -L "$TMPDIR" &&
              "$HALO2_CUBEXX_QUIT" = "$TMPDIR/quit.request" && ! -L "$HALO2_CUBEXX_QUIT" ]];then
            : > "$HALO2_CUBEXX_QUIT"
        fi
        for i in {1..20};do
            [[ $(readlink "/proc/$child/exe") = "$D/h2arm" ]] || break
            sleep .5
        done
        if [[ $(readlink "/proc/$child/exe") = "$D/h2arm" ]];then
            echo "No presentation for ten seconds. Requesting signal shutdown."
            kill -TERM "$child" || true
            for i in {1..10};do kill -0 "$child" 2>/dev/null || break;sleep .5;done
        fi
        if [[ $(readlink "/proc/$child/exe") = "$D/h2arm" ]];then
            echo "Exiting the unresponsive game after 15 seconds"
            kill -KILL "$child" || true
        fi
        rc=0
        wait "$child" || rc=$?
        echo "Halo 2 exit status $rc"
    fi
    exit 143
}
trap stop_game HUP INT TERM
LD_LIBRARY_PATH="$D:/usr/lib32/pulseaudio:/usr/lib32:/lib32" "$D/h2arm" &
child=$!

wait "$child"

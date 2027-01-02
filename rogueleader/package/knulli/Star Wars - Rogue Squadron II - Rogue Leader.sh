#!/bin/bash
# Rogue Leader: starts the native port in /userdata/h700-ports/rogueleader
ports=/userdata/h700-ports
if [ ! -f "$ports/common/h700.sh" ]; then
	python3 "$ports/rogueleader/screen.py" wait 60 "Rogue Leader could not start" "The folder h700-ports/common is missing. It is in the zip file of the game: copy it beside h700-ports/rogueleader.

Press a button to go back."
	exit 1
fi
cd "$ports/rogueleader" && . "$ports/common/h700.sh" && h700_memory 192 || exit 1
h700_run "Rogue Leader" ./run.sh

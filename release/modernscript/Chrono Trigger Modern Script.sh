#!/bin/bash
# Starts the game from Batocera's Ports menu, or anywhere else. What it notices goes into chronotrigger-log.txt beside this file.
HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
exec > "$HERE/chronotrigger-log.txt" 2>&1
echo "Chrono Trigger: Modern Script, $(date), $(uname -r) $(uname -m)"
if [ -d /userdata/saves ]; then         # Batocera, which keeps saves in a place of their own
    echo "Batocera $(cat /usr/share/batocera/batocera.version 2>/dev/null)"
    export PORT_SAVEDIR=/userdata/saves/ports/chrono-trigger-modernscript
    mkdir -p "$PORT_SAVEDIR"
    export DISPLAY="${DISPLAY:-:0.0}"
    timeout 10 vulkaninfo --summary 2>&1 | grep -E "deviceName|driverName|apiVersion"
fi
export PORT_RESDIR="$HERE"
cd "$HERE" || exit 1
RUN=./chronotrigger
chmod +x "$RUN" 2>/dev/null
if [ ! -x "$RUN" ]; then                # a drive that keeps no permissions: run a copy
    RUN=$(mktemp -d)/chronotrigger
    cp ./chronotrigger "$RUN" && chmod +x "$RUN"
fi
"$RUN"
code=$?
echo "the game ended with code $code"
exit $code

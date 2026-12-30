#!/bin/bash
# Starts the game from Batocera's Ports menu, or anywhere else. What it notices goes into chronotrigger-log.txt beside this file.
HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
exec > "$HERE/chronotrigger-log.txt" 2>&1
echo "Chrono Trigger: (D)SNES, $(date), $(uname -r) $(uname -m)"
if [ -d /userdata/saves ]; then         # Batocera, which keeps saves in a place of their own
    echo "Batocera $(cat /usr/share/batocera/batocera.version 2>/dev/null)"
    SAVES=/userdata/saves/ports
    export PORT_SAVEDIR=$SAVES/chrono-trigger-dsnes
    OLD=$SAVES/chrono-trigger-modernscript          # up to 0.5.0: copied while there is no save here, and left as it is
    if ! ls "$PORT_SAVEDIR"/*.sav >/dev/null 2>&1 && ls "$OLD"/*.sav >/dev/null 2>&1; then
        rm -rf "$PORT_SAVEDIR.part"
        if cp -r "$OLD" "$PORT_SAVEDIR.part" \
            && { [ ! -e "$PORT_SAVEDIR" ] || mv "$PORT_SAVEDIR" "$PORT_SAVEDIR-empty-$(date +%s)"; } \
            && mv "$PORT_SAVEDIR.part" "$PORT_SAVEDIR"; then
            echo "copied the saves from $OLD"
        else                                        # not without them: a new game would hide that they are missing
            echo "PROBLEM: the saves could not be copied from $OLD to $PORT_SAVEDIR. Is there room left? The game was not started."
            rm -rf "$PORT_SAVEDIR.part"
            exit 1
        fi
    fi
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

#!/bin/bash
# setup.sh DIR [GAME] : make a copy of the game in DIR that says how it shows and makes the pictures of robots. The project itself stays as it is.
set -e
T=$(cd "$(dirname "$0")"; pwd); mkdir -p "$1/o"; cd "$1"
cp "$T"/*.py "$T"/run.sh .; rm -rf t; rsync -a --exclude work --exclude build --exclude build-trace --exclude omf --exclude omf-trace "$T/../../../recomp/" t/
[ -d game ] || cp -r "${2:-$HOME/Projects/omf-decompiled/C/OMF}" game
python3 hook.py t; python3 trace.py t; make -C t -j"$(nproc)" omf 2>&1 | { grep -E " error|undefined" || true; }

#!/bin/bash
# run.sh BUILD OUT [window]; variables T_*
S=$(cd $(dirname $0); pwd); out=$S/o/$2; mkdir -p $out; g=$(mktemp -d $S/gXXXX); cp -r $S/game/. $g/
if [ -n "$3" ]; then X="SDL_VIDEO_DRIVER=offscreen OMF_DUMP_WINDOW=1 OMF_DUMP_DIR=$out OMF_DUMP_EVERY=${EVERY:-1}"; else X="OMF_HEADLESS=1"; fi
env -u DISPLAY -u WAYLAND_DISPLAY $X SDL_AUDIO_DRIVER=dummy OMF_DISCORD=0 OMF_NO_SOUND=1 OMF_RUN_MS=${MS:-40000} \
OMF_KEYS="2500:ESC,3300:ESC,3900:UP,4050:UP,4200:UP,4350:UP,4500:UP,4650:UP,4800:UP,4950:UP,5100:UP,5400:ENTER,6000:ENTER,6600:ENTER,7200:ENTER,7800:ENTER,8400:ENTER,9000:ENTER" timeout 50 $S/$1/omf --dir $g > $out/log.txt 2>&1
rm -rf "${g:?}"

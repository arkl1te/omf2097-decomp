#!/bin/sh
# Differential self-test of replaced functions on random inputs (see recomp/runtime/selftest.c).
# Usage: GAME=dir selftest.sh omf-trace ADDR:SPEC ...   - each test runs in a private copy of GAME.
# A test written as fight/ADDR:SPEC runs in a fight, lab/ADDR:SPEC in the mech lab, melee/ADDR:SPEC on the screen
# for choosing a pilot; scripted keys go there.
omf=$(realpath "$1"); shift
fail=0 tmp= pid=
clean_up() {                               # also when stopped: leave no game running and no copy behind
    [ -z "$pid" ] || { kill -9 "$pid"; wait "$pid"; } 2>/dev/null
    [ -z "$tmp" ] || rm -rf "$tmp"
    pid= tmp=
}
trap clean_up EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM
for t in "$@"; do
    tmp=$(mktemp -d)
    cp -r "${GAME:?set GAME to a game folder}/." "$tmp/game"
    menu='3000:ESC,5000:ESC,6000:UP,6500:UP,7000:UP,7500:UP,8000:UP,8500:UP,9000:UP'      # skip the intro, TOURNAMENT PLAY
    # The game runs in the background because a signal only interrupts "wait", not a running program.
    case $t in
    fight/*)                               # one player game, default pilot and robot
        OMF_KEYS="$menu,9500:UP,10000:UP,11000:ENTER,13000:ENTER,15000:ENTER,17000:ENTER,19000:ENTER,21000:ENTER" \
            OMF_SELFTEST_MS="${OMF_SELFTEST_MS:-23000}" OMF_SELFTEST_IN=0x1e5c8 \
            OMF_HEADLESS=1 OMF_RUN_MS=300000 OMF_SELFTEST="${t#fight/}" "$omf" --dir "$tmp/game" > "$tmp/out" 2>&1 & ;;
    lab/*)
        OMF_KEYS="$menu,11000:ENTER" OMF_SELFTEST_MS="${OMF_SELFTEST_MS:-16000}" OMF_SELFTEST_IN=0x3bdbc \
            OMF_HEADLESS=1 OMF_RUN_MS=300000 OMF_SELFTEST="${t#lab/}" "$omf" --dir "$tmp/game" > "$tmp/out" 2>&1 & ;;
    melee/*)                               # choosing a pilot for a one player game
        OMF_KEYS="$menu,9500:UP,10000:UP,11000:ENTER" OMF_SELFTEST_MS="${OMF_SELFTEST_MS:-13500}" OMF_SELFTEST_IN=0x1e5e0 \
            OMF_HEADLESS=1 OMF_RUN_MS=300000 OMF_SELFTEST="${t#melee/}" "$omf" --dir "$tmp/game" > "$tmp/out" 2>&1 & ;;
    *)
        OMF_HEADLESS=1 OMF_RUN_MS=300000 OMF_SELFTEST="$t" "$omf" --dir "$tmp/game" > "$tmp/out" 2>&1 & ;;
    esac
    pid=$!
    wait "$pid"
    pid=
    out=$(cat "$tmp/out")
    echo "$out" | grep -E "^selftest|^  run|^  cost|^  not counted|doesn't end|^  EAX=|^\S*omf\S*\(" | head -16
    echo "$out" | grep -q '^selftest.*: MATCH' || { fail=1; echo "$out" | grep -q '^selftest' || {
        if echo "$out" | grep -q '^test begins'; then echo "selftest $t: crashed or stopped in the middle"
        else echo "selftest $t: the game never got to where it starts"; fi; }; }
    clean_up
done
exit $fail

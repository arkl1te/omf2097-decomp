#!/bin/sh
# Differential self-test of replaced functions on random inputs (see recomp/runtime/selftest.c).
# Usage: GAME=dir selftest.sh omf-trace ADDR:SPEC ...   - each test runs in a private copy of GAME.
omf=$(realpath "$1"); shift
fail=0
for t in "$@"; do
    tmp=$(mktemp -d)
    cp -r "${GAME:?set GAME to a game folder}/." "$tmp"
    out=$(OMF_HEADLESS=1 OMF_RUN_MS=300000 OMF_SELFTEST="$t" "$omf" --dir "$tmp" 2>&1)
    echo "$out" | grep -E '^selftest|^  run|^  cost|^  not counted' | head -12
    echo "$out" | grep -q '^selftest.*: MATCH' || { fail=1; echo "$out" | grep -q '^selftest' || echo "selftest $t: did not run"; }
    rm -rf "$tmp"
done
exit $fail

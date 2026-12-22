#!/bin/sh
# Rebuild the tracing binary and difftest the given functions (comma-separated addresses).
# GAME overrides the game folder (each run uses a private copy of it).
# Stops if the build fails, so a stale binary is never tested.
set -e
cd "$(dirname "$0")/../../recomp"
../.venv/bin/python ../tools/recomp/translate.py ../C/OMF/MASTER.DAT gen | tail -1
if ! make -j16 trace > build-trace.log 2>&1; then grep -E 'error' build-trace.log | head; exit 1; fi
S=${CHECK_DIR:-/tmp/omf-check}
mkdir -p "$S"; cp omf-trace "$S/omf"
rm -rf "$S/out"
exec ../.venv/bin/python ../tools/recomp/regress.py "$S/omf" "${GAME:-../C/OMF}" "${COVERAGE:?set COVERAGE to a coverage.py output dir}" "$S/out" --only "$1" --nths "${NTHS:-1,3,20,200}"

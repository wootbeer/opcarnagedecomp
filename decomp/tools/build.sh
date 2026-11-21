#!/bin/sh
# build.sh MODULE [function...]
# Compile src/MODULE.CPP with Turbo C++ 3.0 and compare it with CARNAGE.EXE.
here=$(cd "$(dirname "$0")/.." && pwd)
cd "$here"
m=$(echo "$1" | tr a-z A-Z); shift
tools/dosrun.sh "tcc -c -ml -1 -v -IT:\\INCLUDE -ISRC SRC\\$m.CPP" | grep -iE 'error|warning'
python3 tools/match.py "$m.OBJ" "$@"

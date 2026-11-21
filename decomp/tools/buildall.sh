#!/bin/sh
# Build every module and print the match table.
here=$(cd "$(dirname "$0")/.." && pwd)
cd "$here"
for m in XTERM1 COLLIDE FASTCLOK FILEOPS GLIB1 KEYBOARD MONSTER MYXMS OPTIONS SOUND; do
	tools/build.sh $m | grep -v MATCH
done
python3 tools/status.py .

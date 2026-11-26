#!/bin/sh
# Checks every shader as phones see them (GLSL ES 1.00, strict like the Mali
# and Samsung drivers), with glslangValidator.
# usage: tools/check_shaders.sh path/to/carnage path/to/game/files
set -e
out=$(mktemp -d)
CARNAGE_DUMP_SHADERS="$out" CARNAGE_QUIT=3000 SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-offscreen} SDL_AUDIODRIVER=dummy "$1" "$2" >/dev/null 2>&1 || true
bad=0
for f in "$out"/*; do
	if ! glslangValidator "$f" >/dev/null 2>&1; then
		echo "== $(basename "$f")"; glslangValidator "$f" | grep ERROR; bad=1
	fi
done
echo "$(ls "$out" | wc -l) shaders checked"
rm -rf "$out"
exit $bad

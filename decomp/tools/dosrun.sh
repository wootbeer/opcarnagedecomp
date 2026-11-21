#!/bin/sh
# Run DOS commands in DOSBox without a window. C: is the decomp folder,
# T: is Turbo C++ 3.0 ($TC_DIR, default decomp/tc) and B: is Borland C++ 3.1
# ($BC_DIR, default decomp/bc) for TASM, which the inline asm needs.
# usage: dosrun.sh "cmd1" "cmd2" ...   (the output is printed)
here=$(cd "$(dirname "$0")/.." && pwd)
tc=${TC_DIR:-$here/tc}
bc=${BC_DIR:-$here/bc}
cd "$here"
conf=$(mktemp)
cat > "$conf" <<CONF
[sdl]
output=surface
[cpu]
core=dynamic
cycles=max
[dosbox]
memsize=16
[mixer]
nosound=true
[speaker]
pcspeaker=false
[autoexec]
mount c "$here"
mount b "$bc"
mount t "$tc"
c:
set PATH=T:\\BIN;B:\\BIN
CONF
for c in "$@"; do echo "$c >> OUT.TXT" >> "$conf"; done
echo "exit" >> "$conf"
rm -f OUT.TXT
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 120 dosbox -conf "$conf" -noconsole >/dev/null 2>&1
tr -d '\r' < OUT.TXT 2>/dev/null
rm -f "$conf" OUT.TXT

#!/bin/sh
# view.sh function... : compact disassembly of original functions, one source
# line per row, with globals and string literals named.
here=$(cd "$(dirname "$0")" && pwd)
python3 "$here/cdis.py" "$@" |
	sed -E 's/(bx|ax) = b?\[?[a-z0-9]+\]?\*100  ◦ //g; s/push ax  ◦ pop ax  ◦ //g; s/mov bx,ax  ◦ //g' |
	python3 "$here/strfilt.py" |
	sed -E 's/push ("([^"\\]|\\.)*")  ◦ push &cout  ◦ callf ostream@  ◦ add sp,0x8/cout<<\1/g' | cut -c1-1200

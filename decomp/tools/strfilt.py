"""Filter for cdis output: replace 'push ds  ◦ push 0xNNNN' with the C string
literal at DGROUP:NNNN when NNNN is not the start of a named global."""
from paths import EXE
import sys, re
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
ti = TDInfo(EXE)
G = {s[2]: ti.name(s[0]) for s in ti.syms[:ti.n_globals] if s[3] == 0x236d}
def lit(a):
    fo = ti.file_offset(0x236d, a); b = ti.exe[fo:fo + 300]; b = b[:b.index(0)]
    s = ''.join(c if 32 <= ord(c) < 127 and c not in '"\\' else {'"': '\\"', '\\': '\\\\', '\n': '\\n', '\t': '\\t', '\r': '\\r'}.get(c, '\\x%02x' % ord(c)) for c in b.decode('latin1'))
    return '"' + s + '"'
def rep(m):
    a = int(m.group(1), 16)
    if a in G: return 'push &' + G[a].lstrip('_')
    return 'push ' + lit(a)
for line in sys.stdin:
    sys.stdout.write(re.sub(r'push ds  ◦ push 0x([0-9a-f]{4})', rep, line))

"""Print C definitions (with initial values from the exe) for the globals in
a DGROUP address range. usage: mkdata.py START END"""
from paths import EXE
import sys, re, struct
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
from tdtypes import Types

ti = TDInfo(EXE); ty = Types(ti)
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
gl = sorted((s[2], ti.name(s[0]), s[1]) for s in ti.syms[:ti.n_globals] if s[3] == 0x236d and lo <= s[2] < hi)
expect = [gl[0][0]]
for off, n, t in gl:
    decl = ty.decl(t, n[1:])
    decl = re.sub(r'(?<!un)signed char', 'char', decl)
    base = decl.split(' ' + n[1:])[0]
    dims = [int(x) for x in re.findall(r'\[(\d+)\]', decl)]
    if '*' in decl or '(' in decl:
        base = 'unsigned long'
    esz = {'int': 2, 'unsigned int': 2, 'char': 1, 'unsigned char': 1, 'long': 4, 'unsigned long': 4}.get(base)
    if esz is None:
        print(f"/* {decl}: unhandled type */"); continue
    cnt = 1
    for d in dims: cnt *= d
    fo = ti.file_offset(0x236d, off)
    raw = ti.exe[fo:fo + esz * cnt]
    fmt = {1: 'b', 2: 'h', 4: 'l'}[esz]
    if '*' in decl: dims = [int(x) for x in re.findall(r'\[(\d+)\]', decl)]
    if base.startswith('unsigned'): fmt = fmt.upper()
    vals = list(struct.unpack('<%d%s' % (cnt, fmt), raw))
    def nest(v, ds):
        if not ds: return str(v[0])
        step = len(v) // ds[0]
        parts = [nest(v[i * step:(i + 1) * step], ds[1:]) for i in range(ds[0])]
        return '{' + ', '.join(parts) + '}'
    init = ('{0}' if not any(vals) else nest(vals, dims)) if dims else str(vals[0])
    if base == "char" and dims and any(vals):
        import os
        if os.environ.get("DBG"): print("DBG", base, dims)
        rl = dims[-1]
        rows = [bytes(v & 0xff for v in vals[i:i + rl]) for i in range(0, len(vals), rl)]
        def strish(r):
            t = r.rstrip(b'\0')
            return b'\0' not in t and all(32 <= c < 127 for c in t) and len(t) <= rl
        if all(strish(r) for r in rows) and sum(1 for r in rows if r.strip(b'\0')) * 2 >= len(rows):
            def lit(r):
                return '"' + r.rstrip(b'\0').decode().replace('\\', '\\\\').replace('"', '\\"') + '"'
            init = lit(rows[0]) if len(dims) == 1 else '{' + ', '.join(lit(r) for r in rows) + '}'
    if off != expect[0]: print(f"/* gap of {off - expect[0]} bytes at {expect[0]:#x} */")
    expect[0] = off + esz * cnt
    print(f"{decl} = {init};")

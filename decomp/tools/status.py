"""Progress report: for each module, how many original functions/bytes have a
byte-matching version in src/. usage: status.py [OBJDIR]  (default: decomp/)"""
from paths import EXE, DECOMP
import sys, os, io, contextlib
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
import omf, match

ti = TDInfo(EXE)
addr, fs = match.addr_map(ti), [f for f in ti.functions() if 'INCLUDE' not in f['src']]
mods = ['XTERM1', 'COLLIDE', 'FASTCLOK', 'FILEOPS', 'GLIB1', 'KEYBOARD', 'MONSTER', 'MYXMS', 'OPTIONS', 'SOUND']
tot = [0, 0, 0, 0]
print('| Module | Functions matched | Bytes matched |\n|---|---|---|')
for m in mods:
    mf = [f for f in fs if f['module'] == m]
    done, b = 0, 0
    path = os.path.join(sys.argv[1] if len(sys.argv) > 1 else DECOMP, m + '.OBJ')
    if os.path.exists(path):
        obj = omf.read(path); seg = {}
        for f in mf:
            n = f['name'].split('$')[0].lstrip('@_')
            if not any(p.split('$')[0].lstrip('@_') == n for p in obj['pubs']): continue
            with contextlib.redirect_stdout(io.StringIO()):
                ok = match.compare(ti, obj, n, addr, seg)
            if ok: done += 1; b += f['size']
    allb = sum(f['size'] for f in mf)
    tot = [tot[0] + done, tot[1] + len(mf), tot[2] + b, tot[3] + allb]
    print(f"| {m} | {done} / {len(mf)} | {b:,} / {allb:,} |")
print(f"| **Total** | **{tot[0]} / {tot[1]}** | **{tot[2]:,} / {tot[3]:,} ({100 * tot[2] / tot[3]:.0f}%)** |")

"""Disassemble one original function, grouped by source line, with names for
calls and globals."""
from paths import EXE
import os, tempfile
import sys, subprocess, re, struct
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo

def load(exe=EXE):
    return TDInfo(exe)

def line_table(ti, seg, lo, hi):
    lt = []
    for si, s in enumerate(ti.segs):
        if s[1] != seg: continue
        for c in ti.corrs:
            if c[0] == si + 1:
                lt += [(off, ln) for ln, off in ti.lines[c[2] - 1:c[2] - 1 + c[3]] if lo <= off < hi]
    return sorted(lt)

def disasm(ti, name, globals_seg=0x236d):
    f = [f for f in ti.functions() if f['name'].split('$')[0].lstrip('@_') == name][0]
    code = bytearray(ti.exe[f['file_off']:f['file_off'] + f['size']])
    # Borland 8087 emulator calls: INT 34h-3Bh = FWAIT+ESC D8-DF, INT 3Dh = FWAIT.
    i = 0
    while i < len(code) - 1:
        if code[i] == 0xcd and 0x34 <= code[i + 1] <= 0x3b:
            code[i], code[i + 1] = 0x9b, 0xd8 + code[i + 1] - 0x34
        elif code[i] == 0xcd and code[i + 1] == 0x3d:
            code[i], code[i + 1] = 0x9b, 0x90
        i += 1
    code = bytes(code)
    tmp = os.path.join(tempfile.gettempdir(), 'carnage_f.bin')
    open(tmp, 'wb').write(code)
    out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i8086', '-M', 'intel',
                          '--adjust-vma=%d' % f['off'], tmp], capture_output=True, text=True).stdout
    gl = {s[2]: ti.name(s[0]) for s in ti.syms[:ti.n_globals] if s[3] == globals_seg}
    fn = {(s[3], s[2]): ti.name(s[0]) for s in ti.syms[:ti.n_globals] if s[3] != globals_seg}
    lines = dict(line_table(ti, f['seg'], f['off'], f['off'] + f['size']))
    gaddrs = sorted(gl)
    def gname(v):
        import bisect
        i = bisect.bisect_right(gaddrs, v) - 1
        if i < 0: return None
        base = gaddrs[i]
        return gl[base] + (f'+{v - base}' if v != base else '')
    res = [f"; {f['name']}  {f['seg']:04x}:{f['off']:04x} size {f['size']}  {f['src']}"]
    from tdtypes import Types
    ty = Types(ti)
    CL = {10: 'param', 4: 'reg', 2: 'auto', 0: 'static'}
    segrec = [s for s in ti.segs if s[1] == f['seg'] and s[2] <= f['off'] < s[2] + s[3]][0]
    for sc in ti.scopes[segrec[4] - 1:segrec[4] - 1 + segrec[5]]:
        if f['off'] <= sc[4] < f['off'] + f['size']:
            for sy in ti.syms[sc[0] - 1:sc[0] - 1 + sc[1]]:
                o = sy[2] - 65536 if sy[2] > 32767 else sy[2]
                res.append(f";   scope@{sc[4]:04x}: {CL.get(sy[4], sy[4])} {o:+d}  {ty.decl(sy[1], ti.name(sy[0]))}")
    for l in out.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)', l)
        if not m: continue
        a = int(m.group(1), 16); ins = m.group(3)
        if a in lines: res.append(f"    ; ---- line {lines[a]}")
        mm = re.search(r'call\s+0x([0-9a-f]+),0x([0-9a-f]+)', ins)
        if mm:
            off, seg = int(mm.group(1), 16), int(mm.group(2), 16)
            ins += f"   ; {fn.get((seg, off), '?')}"
        else:
            for g in ([] if 'bp' in ins else re.findall(r'\[(?:[a-z]+\+)?0x([0-9a-f]+)\]|ds:0x([0-9a-f]+)', ins)):
                v = int(g[0] or g[1], 16)
                n = gname(v)
                if n: ins += f"   ; {n}"
        res.append(f"  {a:04x}: {m.group(2):24} {ins}")
    return '\n'.join(res)

if __name__ == '__main__':
    print(disasm(load(), sys.argv[1]))

"""Compact disassembly for writing C: one function, grouped by source line,
globals named (sd[.][9] style for 2D int arrays), common Borland idioms
collapsed. usage: cdis.py name [name...]"""
import sys, re, bisect
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import dis as D
from tdinfo import TDInfo
from tdtypes import Types

ti = D.load(); ty = Types(ti)
G = {}
for s in ti.syms[:ti.n_globals]:
    if s[3] == 0x236d:
        G[s[2]] = (ti.name(s[0]).lstrip('_'), s[1])
GA = sorted(G)
FN = {(s[3], s[2]): ti.name(s[0]).lstrip('@').split('$')[0] for s in ti.syms[:ti.n_globals] if s[3] != 0x236d}

def gname(v, scaled_row=None):
    i = bisect.bisect_right(GA, v) - 1
    if i < 0: return None
    base = GA[i]; n, t = G[base]; off = v - base
    decl = ty.decl(t, 'X')
    m = re.match(r'(\w[\w ]*?)\s*X((?:\[\d+\])*)$', decl.replace('far ', ''))
    dims = [int(x) for x in re.findall(r'\[(\d+)\]', decl)]
    esz = {'int': 2, 'unsigned int': 2, 'signed char': 1, 'unsigned char': 1, 'long': 4}.get(m.group(1).strip(), 4) if m else 2
    if '*' in decl: esz = 4
    if len(dims) == 2 and scaled_row:
        i2 = off // esz
        if off % esz: return f"{n}[{scaled_row}]+{off}"
        return f"{n}[{scaled_row}][{i2}]" if i2 < dims[1] else f"{n}[{scaled_row}+{i2 // dims[1]}][{i2 % dims[1]}]"
    if dims and off % esz == 0 and off // esz < dims[0] * (dims[1] if len(dims) > 1 else 1):
        if len(dims) == 2 and off:
            return f"{n}[{off // esz // dims[1]}][{off // esz % dims[1]}]"
        return f"{n}[{off // esz}]" if off else n
    if off >= (dims[0] if dims else 1) * esz * (dims[1] if len(dims) > 1 else 1) and i + 1 < len(GA):
        pass
    return n + (f"+{off}" if off else '')

def run(name):
    f = [f for f in ti.functions() if f['name'].split('$')[0].lstrip('@_') == name][0]
    txt = D.disasm(ti, name)
    out = []
    lines = txt.split('\n')
    # header + locals
    for l in lines:
        if l.startswith(';   scope'):
            out.append(l.replace(';   scope@', '  ; '))
        elif l.startswith('; @'):
            out.append(l)
    names = {}
    for l in lines:
        mm = re.match(r';   scope@\w+: (\w+) ([+-]\d+)\s+(.*)', l)
        if mm and mm.group(1) in ('param', 'auto'):
            names[int(mm.group(2))] = re.sub(r'(\[\d+\])+$', '', mm.group(3).split()[-1]).lstrip('*')
    ins = []
    for l in lines:
        m = re.match(r'\s+; ---- line (\d+)', l)
        if m: ins.append(('L', m.group(1))); continue
        m = re.match(r'  ([0-9a-f]{4}): (?:[0-9a-f]{2} )+\s+(.*?)(?:\s+;.*)?$', l)
        if m: ins.append((m.group(1), m.group(2).strip()))
    # names in operands
    def nm(s, row=None):
        def rep(mm):
            reg, v = mm.group(1), int(mm.group(2), 16)
            if reg in ('bp+', 'bp-'):
                return mm.group(0)
            g = gname(v, row if reg else None)
            return f"[{reg or ''}{g}]" if g else mm.group(0)
        s = re.sub(r'\[((?:bx|si|di|bp)[+-])?0x([0-9a-f]+)\]', rep, s)
        s = re.sub(r'ds:0x([0-9a-f]+)', lambda mm: gname(int(mm.group(1), 16)) or mm.group(0), s)
        s = re.sub(r'call\s+0x([0-9a-f]+):0x([0-9a-f]+)', lambda mm: 'callf ' + FN.get((int(mm.group(1), 16), int(mm.group(2), 16)), mm.group(0)), s)
        s = re.sub(r'\[bp([+-])0x([0-9a-f]+)\]', lambda mm: '[' + names.get(int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1), mm.group(0)[1:-1]) + ']', s)
        s = s.replace('WORD PTR ', 'w').replace('BYTE PTR ', 'b').replace('DWORD PTR ', 'd').replace('QWORD PTR ', 'q')
        return s
    i = 0; row = None; res = []
    while i < len(ins):
        a, s = ins[i]
        if a == 'L': res.append(f" ;{s}"); i += 1; continue
        # X*100 -> bx
        seq = [x[1] for x in ins[i:i + 4]]
        if len(seq) == 4 and seq[1] == 'cbw' and seq[2] == 'imul   ax,ax,0x64' and seq[3] == 'mov    bx,ax' and seq[0].startswith('mov    al,'):
            row = nm(seq[0][10:]).replace('bBYTE', '').replace('b[', '[')
            res.append(f"  {a} bx = {row}*100"); i += 4; continue
        if len(seq) >= 3 and seq[1] == 'cbw' and seq[2] == 'imul   ax,ax,0x64' and seq[0].startswith('mov    al,'):
            row = nm(seq[0][10:]); res.append(f"  {a} ax = {row}*100"); i += 3; continue
        if s.startswith('call') and 'call   0x' in s and ':' not in s:
            t = int(s.split('0x')[1], 16)
            s = 'call ' + FN.get((f['seg'], t), hex(t))
        res.append(f"  {a} {nm(s, row if 'bx+' in s else None)}")
        i += 1
    # one row per source line
    rows, cur = [], ''
    for r in res:
        if r.startswith(' ;'):
            if cur: rows.append(cur)
            cur = r[1:]
        else:
            cur += '  ◦ ' + re.sub(r'^\s*[0-9a-f]{4} ', '', r).replace('    ', ' ').replace('   ', ' ')
    rows.append(cur)
    return '\n'.join([o for o in out if not o.startswith('  ;')] +
                     ['; locals: ' + ', '.join(sorted({o.split(None, 3)[-1] + '(' + o.split()[2] + o.split()[3] + ')' for o in out if o.startswith('  ;')}))] + rows)

if __name__ == '__main__':
    for n in sys.argv[1:]:
        print(run(n))

"""Write CARNAGE.H: every game global (extern, original type) and every game
function prototype (original signature), from the debug info."""
import sys, re
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
from tdtypes import Types

PRIM = {'v': 'void', 'zc': 'char', 'c': 'char', 'uc': 'unsigned char', 'i': 'int', 'ui': 'unsigned int',
        'l': 'long', 'ul': 'unsigned long', 's': 'short', 'us': 'unsigned short', 'f': 'float', 'd': 'double', 'e': '...'}

def demangle_params(m):
    out, q = [], 0
    while q < len(m):
        ptr = ''
        while m[q] in 'nxp':
            ptr += {'n': 'far *', 'x': 'const ', 'p': '*'}[m[q]]; q += 1
        if m[q] == 't':
            out.append(out[int(m[q + 1]) - 1]); q += 2; continue
        for k in ('zc', 'uc', 'ui', 'ul', 'us', 'c', 'i', 'l', 's', 'f', 'd', 'v', 'e'):
            if m.startswith(k, q):
                base = PRIM[k]; q += len(k); break
        else:
            raise ValueError(m)
        const = 'const ' if 'const ' in ptr else ''
        stars = ptr.replace('const ', '')
        out.append(f"{const}{base}{(' ' + stars) if stars else ''}")
    return 'void' if out == ['void'] else ', '.join(out)

def main(exe, out):
    ti = TDInfo(exe); ty = Types(ti)
    game_mods = {ti.name(m[0]) for m in ti.mods} - {'XTERM1'} | {'XTERM1'}
    fs = ti.functions()
    gl = sorted((s[2], ti.name(s[0]), s[1]) for s in ti.syms[:ti.n_globals] if s[3] == 0x236d)
    w = open(out, 'w', newline='\r\n')
    w.write("// CARNAGE.H -- Operation Carnage globals and functions, with their original\n"
            "// names and types (from the debug info in CARNAGE.EXE).\n\n"
            "#ifndef CARNAGE_H\n#define CARNAGE_H\n\n")
    for mod in ['XTERM1', 'COLLIDE', 'FASTCLOK', 'FILEOPS', 'GLIB1', 'KEYBOARD', 'MONSTER', 'MYXMS', 'OPTIONS', 'SOUND']:
        w.write(f"// {mod}.CPP\n")
        for f in fs:
            if f['module'] != mod or 'INCLUDE' in f['src']: continue
            n = f['name']
            if n == '_main': continue
            m = re.match(r'@(\w+)\$q(\w*)', n)
            sym = [s for s in ti.syms[:ti.n_globals] if ti.name(s[0]) == n][0]
            rt = ty.decl(ty.rec(sym[1])[4], '').strip() if ty.rec(sym[1])[0] == 35 else 'void'
            rt = rt
            if m.group(2) == 've':
                w.write(f"void interrupt {m.group(1)}(...);\n"); continue
            w.write(re.sub(r'(?<!un)signed char', 'char', f"{rt} {m.group(1)}({demangle_params(m.group(2))});\n"))
        w.write("\n")
    w.write("// Globals, in data segment order\n")
    skip = ('_errno', '_environ', '_cin', '_cout', '_cerr', '_clog', '_daylight', '_timezone', '_tzname', 'DATASEG@')
    for off, n, tyi in gl:
        if n.startswith('__') or '@' in n or n in skip: continue
        if off >= 0x82f4 and off < 0x83f4: continue  # DiamondWare structs, declared by SOUND.CPP
        d = ty.decl(tyi, n[1:])
        if d.startswith('/*func*/'):
            d = 'void interrupt (far *oldkeybhandler)(...)'
        w.write(re.sub(r'(?<!un)signed char', 'char', f"extern {d};\n"))
    w.write("\n#endif\n")

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])

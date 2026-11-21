"""Compare compiled functions in an .OBJ with the originals in CARNAGE.EXE.
Fixups are checked too: a reference to a global must land on the same
address (symbol + offset) as in the original, a far call on the same
function. References into the module's own data (string literals, float
constants) must be consistent with one placement of that data.
usage: match.py [-v] OBJ name [name...]"""
from paths import EXE
import sys, struct
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
import omf

DGROUP = 0x236d

def compare(ti, obj, name, addr, segbase, verbose=False):
    f = [f for f in ti.functions() if f['name'].split('$')[0].lstrip('@_') == name][0]
    orig = ti.exe[f['file_off']:f['file_off'] + f['size']]
    pub = [p for p in obj['pubs'] if p.split('$')[0].lstrip('@_') == name][0]
    code, fx, myseg = omf.function_bytes(obj, pub)
    covered, problems = set(), []
    def same_string(segname, ours, theirs):
        # A string literal whose place in the data segment depends on functions
        # not decompiled yet: accept it if the text is identical.
        if segname not in obj['segs']: return False
        mine = bytes(obj['data'].get(obj['segs'].index(segname), b''))
        end = mine.find(b'\0', ours)
        if end < 0 or end - ours < 1: return False
        txt = mine[ours:end + 1]
        if not all(c >= 32 or c in (9, 10, 13) for c in txt[:-1]): return False
        fo = ti.file_offset(0x236d, theirs)
        return ti.exe[fo:fo + len(txt)] == txt
    def near_call(pos, seg, off):
        # TLINK turns a far call into the same segment into NOP / PUSH CS / CALL near.
        if pos >= 1 and code[pos - 1] == 0x9a and orig[pos - 1:pos + 2] == b'\x90\x0e\xe8' and seg == f['seg']:
            rel = int.from_bytes(orig[pos + 2:pos + 4], 'little')
            if (f['off'] + pos + 4 + rel) & 0xffff == off & 0xffff:
                covered.add(pos - 1)
                return True
        return False
    my_off = obj['pubs'][pub][1]
    for pos, loc, kind, tgt, disp in fx:
        n = omf.FIX_SIZE.get(loc, 2)
        covered.update(range(pos, pos + n))
        if pos + n > len(orig):
            continue
        ov = int.from_bytes(orig[pos:pos + n], 'little')
        cv = int.from_bytes(code[pos:pos + n], 'little')
        if kind == 'seg' and tgt.startswith('@'):
            kind = 'ext'  # call to an out-of-line inline function (one shared copy in the exe)
        if kind == 'ext':
            if tgt not in addr:
                problems.append(f"+{pos:#x}: unknown symbol {tgt}"); continue
            seg, off = addr[tgt]
            if loc in (1, 5):
                want = (off + cv + disp) & 0xffff
                if ov != want: problems.append(f"+{pos:#x}: {tgt}+{cv + disp} -> {want:#x}, original {ov:#x}")
            elif loc == 2:
                if ov != seg: problems.append(f"+{pos:#x}: seg of {tgt}")
            elif loc == 3:
                if not near_call(pos, seg, off + (cv & 0xffff) + disp):
                    if ov != (seg << 16 | (off + (cv & 0xffff) + disp) & 0xffff):
                        problems.append(f"+{pos:#x}: far ptr to {tgt}")
        elif kind == 'seg':
            # own segment: code -> far call to a function in this module; data -> literals
            val = (cv & 0xffff) + disp if loc != 2 else 0
            if tgt == myseg and loc == 3:
                target_pub = [p for p, (s, o) in obj['pubs'].items() if obj['segs'][s] == myseg and o == val]
                if not target_pub or target_pub[0] not in addr or not (
                        near_call(pos, *addr[target_pub[0]]) or (addr[target_pub[0]][0] << 16 | addr[target_pub[0]][1]) == ov):
                    problems.append(f"+{pos:#x}: local far call {target_pub}")
            elif loc in (1, 5):
                base = (ov - val) & 0xffff
                if same_string(tgt, val, ov):
                    pass
                elif segbase.setdefault(tgt, base) != base:
                    problems.append(f"+{pos:#x}: {tgt} data placement inconsistent")
            elif loc == 2:
                pass
            else:
                problems.append(f"+{pos:#x}: unhandled fixup loc {loc} to {tgt}")
        else:
            problems.append(f"+{pos:#x}: unhandled fixup {kind} {tgt}")
    # push cs / call near to a function defined earlier in this file: the
    # compiler resolves it itself, so check it lands on the same function.
    bypos = {o: p for p, (sg, o) in obj['pubs'].items() if obj['segs'][sg] == myseg}
    for p in range(len(code) - 3):
        if code[p:p + 2] == b'\x0e\xe8' and orig[p:p + 2] == b'\x0e\xe8' and p + 2 not in covered:
            ours = (my_off + p + 4 + int.from_bytes(code[p + 2:p + 4], 'little')) & 0xffff
            theirs = (f['off'] + p + 4 + int.from_bytes(orig[p + 2:p + 4], 'little')) & 0xffff
            tgt = bypos.get(ours)
            if tgt and addr.get(tgt) == (f['seg'], theirs):
                covered.update((p + 2, p + 3))
    diffs = [i for i in range(max(len(code), len(orig)))
             if i not in covered and (i >= len(code) or i >= len(orig) or code[i] != orig[i])]
    if pub != f['name']:
        problems.append(f"signature {pub} should be {f['name']}")
    ok = not diffs and not problems and len(code) == len(orig)
    msg = f"{name}: {'MATCH' if ok else 'differs'}  ours {len(code)} bytes, original {len(orig)}"
    if diffs: msg += f", first byte difference at +{diffs[0]:#x}"
    if problems: msg += f", {len(problems)} wrong reference(s)"
    print(msg)
    if verbose or (problems and not diffs):
        for p in (problems if verbose else problems[:3]): print('   ', p)
    return ok

def addr_map(ti):
    return {ti.name(s[0]): (s[3], s[2]) for s in ti.syms[:ti.n_globals]}

if __name__ == '__main__':
    args = sys.argv[1:]
    verbose = args[0] == '-v'
    if verbose: args = args[1:]
    ti = TDInfo(EXE)
    obj = omf.read(args[0])
    addr, segbase = addr_map(ti), {}
    fnames = {f['name'] for f in ti.functions()}
    names = args[1:] or [p.split('$')[0].lstrip('@_') for p in obj['pubs'] if p in fnames]
    ok = all([compare(ti, obj, n, addr, segbase, verbose) for n in names])
    sys.exit(0 if ok else 1)

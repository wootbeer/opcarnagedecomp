"""Read the Borland Turbo Debugger (TDS 3.10) symbol table appended to CARNAGE.EXE.

Gives the original function, global and local names with their addresses,
the module each lives in, and the source-line table (line -> code offset).
"""
import struct, sys, json

class TDInfo:
    def __init__(self, exe):
        d = open(exe, 'rb').read()
        cblp, cp = struct.unpack_from('<HH', d, 2)
        self.hdr_bytes = struct.unpack_from('<H', d, 8)[0] * 16
        img = (cp - 1) * 512 + (cblp or 512)
        self.exe = d
        t = d[img:]
        assert t[:2] == b'\xfb\x52', 'no TDS debug info'
        (_, ver, pool_size, n_names, n_types, n_members, n_syms, n_globals,
         n_mods, n_locals, n_scopes, n_lines, n_srcs, n_segs, n_corrs) = struct.unpack_from('<HHI12H', t, 0)
        ext = struct.unpack_from('<H', t, 46)[0]
        names = t[len(t) - pool_size:].split(b'\0')
        self.name = lambda i: names[i - 1].decode('latin1') if 0 < i <= len(names) else ''
        p = 48 + ext
        def table(n, fmt):
            nonlocal p
            sz = struct.calcsize(fmt)
            out = [struct.unpack_from(fmt, t, p + sz * i) for i in range(n)]
            p += sz * n
            return out
        self.syms = table(n_syms, '<HHHHB')        # name, type, offset, segment, class bits
        self.mods = table(n_mods, '<HBBHHHHHH')    # name, lang, model, sym idx/count, src idx/count, corr idx/count
        self.srcs = table(n_srcs, '<HI')           # name, dos timestamp
        self.lines = table(n_lines, '<HH')         # line, code offset
        self.scopes = table(n_scopes, '<6H')       # sym idx, sym count, parent, function sym, offset, length
        self.segs = table(n_segs, '<8H')           # module, code seg, code offset, length, scope idx/count, corr idx/count
        self.corrs = table(n_corrs, '<4H')         # segment, source, line idx, line count
        self.n_globals = n_globals
        self.types_at = p

    def file_offset(self, seg, off):
        return self.hdr_bytes + seg * 16 + off

    def module_of(self, seg, off):
        for s in self.segs:
            if s[1] == seg and s[2] <= off < s[2] + s[3]:
                return self.name(self.mods[s[0] - 1][0])
        return None

    def functions(self):
        """Game functions (those inside a debug module), sorted by address, with
        size and source-line range."""
        out = []
        for s in self.segs:
            mod = self.name(self.mods[s[0] - 1][0])
            lo, hi = s[2], s[2] + s[3]
            fs = sorted({(sy[2], self.name(sy[0])) for sy in self.syms[:self.n_globals]
                         if sy[3] == s[1] and lo <= sy[2] < hi and '$q' in self.name(sy[0])
                         or (sy[3] == s[1] and lo <= sy[2] < hi and self.name(sy[0]) == '_main')})
            # line table for this segment
            lt = []
            for c in self.corrs:
                if c[0] == self.segs.index(s) + 1:
                    src = self.name(self.srcs[c[1] - 1][0])
                    lt += [(off, ln, src) for ln, off in self.lines[c[2] - 1:c[2] - 1 + c[3]]]
            lt.sort()
            for i, (off, nm) in enumerate(fs):
                end = fs[i + 1][0] if i + 1 < len(fs) else hi
                ls = [(ln, src) for o, ln, src in lt if off <= o < end]
                out.append(dict(module=mod, name=nm, seg=s[1], off=off, size=end - off,
                                file_off=self.file_offset(s[1], off),
                                src=ls[0][1] if ls else '', first_line=min((l for l, _ in ls), default=0),
                                last_line=max((l for l, _ in ls), default=0)))
        return out

if __name__ == '__main__':
    ti = TDInfo(sys.argv[1])
    for f in ti.functions():
        print(f"{f['module']:9} {f['seg']:04x}:{f['off']:04x} {f['size']:6} {f['src']}:{f['first_line']}-{f['last_line']}  {f['name']}")

def dump(exe, out):
    ti = TDInfo(exe)
    fs = ti.functions()
    w = open(out, 'w')
    w.write('# CARNAGE.EXE symbol map, read from the Borland debug info left in the exe.\n')
    w.write('# Names are the original ones. seg is load-relative (paragraphs).\n\n')
    w.write('## Functions (module, seg:off, size, source lines, name)\n\n')
    func_by_sym = {}
    for f in fs:
        w.write(f"{f['module']:9} {f['seg']:04x}:{f['off']:04x} {f['size']:6}  {f['src']}:{f['first_line']}-{f['last_line']}  {f['name']}\n")
    w.write('\n## Globals in the game modules (seg:off, name)\n\n')
    gl = []
    for m in ti.mods:
        for sy in ti.syms[m[3] - 1:m[3] - 1 + m[4]]:
            n = ti.name(sy[0])
            if '$q' not in n and n != '_main':
                gl.append((ti.name(m[0]), sy[3], sy[2], n, sy[1]))
    for mod, seg, off, n, ty in gl:
        w.write(f"{mod:9} {seg:04x}:{off:04x}  {n}  (type {ty})\n")
    w.write('\n## Locals and parameters per scope (function, bp offset or address, name)\n\n')
    for sc in ti.scopes:
        fn = ti.name(ti.syms[sc[3] - 1][0]) if sc[3] else '?'
        loc = [f"{ti.name(s[0])}@{s[2] - 65536 if s[2] > 32767 else s[2]}" for s in ti.syms[sc[0] - 1:sc[0] - 1 + sc[1]]]
        w.write(f"{fn}: {' '.join(loc)}\n")
    w.close()

if __name__ == '__main__' and len(sys.argv) > 2:
    dump(sys.argv[1], sys.argv[2])

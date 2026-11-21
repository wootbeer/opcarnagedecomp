"""Turn TDS type indexes into C declarations."""
import struct
BASIC = {0: 'void', 4: 'signed char', 5: 'int', 6: 'long', 8: 'unsigned char', 9: 'unsigned int',
         10: 'unsigned long', 12: 'char', 13: 'float', 14: 'real48', 15: 'double', 16: 'long double', 40: 'bool'}

class Types:
    def __init__(self, ti):
        self.ti = ti
        self.T = ti.exe[len(ti.exe) - (len(ti.exe) - (ti.hdr_bytes + 0)):]  # placeholder
        d = ti.exe
        cblp, cp = struct.unpack_from('<HH', d, 2)
        self.T = d[(cp - 1) * 512 + (cblp or 512):]
        self.base = ti.types_at
        self.mbase = self.base + 8 * 3355

    def rec(self, i):  # 1-based
        r = self.T[self.base + 8 * (i - 1):self.base + 8 * i]
        return r[0], struct.unpack_from('<H', r, 1)[0], struct.unpack_from('<H', r, 3)[0], r[5], struct.unpack_from('<H', r, 6)[0]

    def members(self, idx):
        out = []
        while True:
            info, nm, ty = struct.unpack_from('<BHH', self.T, self.mbase + 5 * (idx - 1))
            out.append((self.ti.name(nm), ty, info))
            idx += 1
            if info & 0x80 or len(out) > 200:
                return out

    def decl(self, i, var):
        """C declaration of var with type i."""
        tid, nm, size, x, ext = self.rec(i)
        name = self.ti.name(nm)
        if tid in BASIC:
            return f"{name or BASIC[tid]} {var}".strip()
        if tid == 26:  # array
            et = self.rec(ext)
            n = size // et[2] if et[2] else 0
            return self.decl(ext, f"{var}[{n}]")
        if tid in (21, 22):  # near/far pointer
            far = 'far ' if tid == 22 else ''
            inner = f"{far}*{var}"
            if self.rec(ext)[0] == 26:
                inner = f"({inner})"
            return self.decl(ext, inner)
        if tid in (30, 31, 45):
            kw = {30: 'struct', 31: 'union', 45: 'class'}[tid]
            return f"{kw} {name or f'anon{i}'} {var}"
        if tid == 34:
            return f"enum {name} {var}"
        if tid == 35:
            return f"/*func*/ {var}()"
        return f"/*tid{tid} size{size}*/ {var}"

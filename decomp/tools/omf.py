"""Minimal OMF (Borland .OBJ) reader: code bytes per segment, fixups with
their targets, public and external symbols. Enough to compare compiled
functions against CARNAGE.EXE."""
import struct

FIX_SIZE = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 6, 13: 4}

def read(path):
    d = open(path, 'rb').read()
    p = 0
    lnames, segs, grps, exts, pubs, virs = [''], [None], [None], [None], {}, [None]
    data = {}      # seg index -> bytearray
    fixups = {}    # seg index -> list of (pos, loc, kind, target, disp)
    tthreads, last = {}, None
    def idx(b, q):
        v = b[q]
        if v & 0x80:
            return ((v & 0x7f) << 8) | b[q + 1], q + 2
        return v, q + 1
    while p < len(d):
        t, ln = d[p], struct.unpack_from('<H', d, p + 1)[0]
        r = d[p + 3:p + 3 + ln - 1]
        p += 3 + ln
        if t == 0x96:  # LNAMES
            q = 0
            while q < len(r):
                n = r[q]; lnames.append(r[q + 1:q + 1 + n].decode('latin1')); q += 1 + n
        elif t in (0x98, 0x99):  # SEGDEF
            attr = r[0]; q = 1
            if attr >> 5 == 0: q += 3
            q += 2
            nm, q = idx(r, q)
            segs.append(lnames[nm])
        elif t == 0x88 and len(r) > 2 and r[1] == 0xec:  # Borland VIRDEF (out-of-line inline function)
            pass
        elif t == 0xb0:  # COMDEF (Borland uses it for out-of-line inline functions)
            q = 0
            while q < len(r):
                n = r[q]; exts.append(r[q + 1:q + 1 + n].decode('latin1')); virs.append(exts[-1]); q += 1 + n
                _, q = idx(r, q)
                dt = r[q]; q += 1
                def vnum(q):
                    b = r[q]
                    return (q + 1) if b < 0x81 else q + 1 + {0x81: 2, 0x84: 3, 0x88: 4}[b]
                if dt == 0x61: q = vnum(vnum(q))
                elif dt == 0x62: q = vnum(q)
                else: _, q = idx(r, q)
        elif t == 0x9a:  # GRPDEF
            nm, _ = idx(r, 0); grps.append(lnames[nm])
        elif t in (0x8c, 0xb4):  # EXTDEF / LEXTDEF
            q = 0
            while q < len(r):
                n = r[q]; exts.append(r[q + 1:q + 1 + n].decode('latin1')); q += 1 + n
                _, q = idx(r, q)
        elif t in (0x90, 0x91, 0xb6):  # PUBDEF / LPUBDEF
            q = 0
            g, q = idx(r, q); s, q = idx(r, q)
            if s == 0: q += 2
            while q < len(r):
                n = r[q]; name = r[q + 1:q + 1 + n].decode('latin1'); q += 1 + n
                off = struct.unpack_from('<H', r, q)[0]; q += 2
                _, q = idx(r, q)
                pubs[name] = (s, off)
        elif t in (0xa0, 0xa1):  # LEDATA
            s, q = idx(r, 0)
            if s >= len(segs) or segs[s].startswith('@'):
                last = (s, struct.unpack_from('<H', r, q)[0]); continue
            off = struct.unpack_from('<H', r, q)[0]; q += 2
            buf = data.setdefault(s, bytearray())
            chunk = r[q:]
            if len(buf) < off + len(chunk):
                buf.extend(b'\0' * (off + len(chunk) - len(buf)))
            buf[off:off + len(chunk)] = chunk
            last = (s, off)
        elif t in (0x9c, 0x9d) and last and (last[0] >= len(segs) or segs[last[0]].startswith('@')):
            continue
        elif t in (0x9c, 0x9d):  # FIXUPP
            q = 0
            while q < len(r):
                b = r[q]
                if not b & 0x80:  # THREAD
                    is_frame, method, thr = b & 0x40, (b >> 2) & 7, b & 3
                    q += 1
                    i = 0
                    if method < 3:
                        i, q = idx(r, q)
                    if not is_frame:
                        tthreads[thr] = (method & 3, i)
                    continue
                loc = (b >> 2) & 0xf
                dro = ((b & 3) << 8) | r[q + 1]
                q += 2
                fd = r[q]; q += 1
                if not fd & 0x80:
                    fm = (fd >> 4) & 7
                    if fm < 3: _, q = idx(r, q)
                if fd & 0x08:
                    tm, ti_ = tthreads[fd & 3]
                else:
                    tm = fd & 3
                    ti_, q = idx(r, q)
                disp = 0
                if not fd & 0x04:
                    disp = struct.unpack_from('<H', r, q)[0]; q += 2
                kind, target = {0: ('seg', lambda i: segs[i] if i < len(segs) else virs[i - 0x4000] if 0x4000 < i < 0x4000 + len(virs) else f'vseg{i}'), 1: ('grp', lambda i: grps[i]),
                                2: ('ext', lambda i: exts[i])}.get(tm, ('frame', lambda i: i))
                s, off = last
                fixups.setdefault(s, []).append((off + dro, loc, kind, target(ti_), disp))
    return dict(segs=segs, pubs=pubs, data=data, fixups=fixups, exts=exts)

def function_bytes(obj, name):
    """(bytes, fixups relative to the function start, segment name)."""
    s, off = obj['pubs'][name]
    starts = sorted(o for (ss, o) in obj['pubs'].values() if ss == s and o > off)
    end = starts[0] if starts else len(obj['data'][s])
    code = bytes(obj['data'][s][off:end])
    fx = [(p - off, loc, kind, tgt, disp) for (p, loc, kind, tgt, disp) in obj['fixups'].get(s, ()) if off <= p < end]
    return code, fx, obj['segs'][s]

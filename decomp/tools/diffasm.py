"""Instruction-level diff between our compiled function and the original.
usage: diffasm.py OBJ name"""
from paths import EXE
import os, tempfile
import sys, subprocess, re, difflib
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from tdinfo import TDInfo
import omf

def fpfix(code):
    code = bytearray(code)
    for i in range(len(code) - 1):
        if code[i] == 0xcd and 0x34 <= code[i + 1] <= 0x3b:
            code[i], code[i + 1] = 0x9b, 0xd8 + code[i + 1] - 0x34
        elif code[i] == 0xcd and code[i + 1] == 0x3d:
            code[i], code[i + 1] = 0x9b, 0x90
    return bytes(code)

def dis(code):
    tmp = os.path.join(tempfile.gettempdir(), 'carnage_d.bin')
    open(tmp, 'wb').write(fpfix(code))
    out = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i8086', '-M', 'intel', tmp],
                         capture_output=True, text=True).stdout
    res = []
    for l in out.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(.*)', l)
        if m:
            ins = re.sub(r'0x[0-9a-f]+', 'N', m.group(3)) if re.search(r'j|call|ds:', m.group(3)) else m.group(3)
            res.append((int(m.group(1), 16), ins))
    return res

ti = TDInfo(EXE)
obj = omf.read(sys.argv[1]); name = sys.argv[2]
f = [f for f in ti.functions() if f['name'].split('$')[0].lstrip('@_') == name][0]
orig = ti.exe[f['file_off']:f['file_off'] + f['size']]
pub = [p for p in obj['pubs'] if p.split('$')[0].lstrip('@_') == name][0]
code, fx, _ = omf.function_bytes(obj, pub)
fx = {p for (q, loc, *_r) in fx for p in range(q, q + omf.FIX_SIZE.get(loc, 2))}
code = bytearray(code)
for p in fx:
    if p < len(orig) and p < len(code): code[p] = orig[p]
a, b = dis(orig), dis(bytes(code))
for l in difflib.unified_diff([f"{i}" for _, i in a], [f"{i}" for _, i in b], 'original', 'ours', n=2, lineterm=''):
    try: print(l)
    except BrokenPipeError: break

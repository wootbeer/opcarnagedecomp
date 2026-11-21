"""Block scopes of a function with source line ranges: scopes.py name"""
import sys, bisect
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import dis as D
t = D.load()
f = [f for f in t.functions() if f['name'].split('$')[0].lstrip('@_') == sys.argv[1]][0]
seg = [s for s in t.segs if s[1] == f['seg'] and s[2] <= f['off'] < s[2] + s[3]][0]
lt = dict(D.line_table(t, f['seg'], f['off'], f['off'] + f['size'])); ks = sorted(lt)
line = lambda o: lt[ks[max(0, bisect.bisect_right(ks, o) - 1)]]
for sc in t.scopes[seg[4] - 1:seg[4] - 1 + seg[5]]:
    if f['off'] <= sc[4] < f['off'] + f['size']:
        print(line(sc[4]), line(sc[4] + sc[5] - 1), [t.name(s[0]) for s in t.syms[sc[0] - 1:sc[0] - 1 + sc[1]]])

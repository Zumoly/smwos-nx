#!/usr/bin/env python3
"""smwos-nx: calls for the web monitor (app/src/smwos_webmon.cpp) in the generated code. Idempotent; run again after a
codegen.   python tools/smwos_webmon_inserts.py [app/generated] [--off]"""
import glob, os, re, sys
A = [a for a in sys.argv[1:] if a != '--off']; OFF = '--off' in sys.argv
G = A[0] if A else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
A0, A1 = '/*smwos_webmon_inserts.py*/ ', ' /*webmon end*/'  # on lines that are there: a line more and the PGO profile is lost
EV = 'smwos_webmon_event(base, %s);'
AT = {'82585DE8': 'smwos_webmon_built(base, ctx.r3.u32);', '82585F08': 'smwos_webmon_gone(base, ctx.r3.u32);',
      '828BFDB0': EV % '0, ctx.r3.u32, ctx.r4.u32, 0.0', '828BFD08': EV % '2, ctx.r3.u32, ctx.r4.u32, ctx.f1.f64',
      '828BFC58': EV % '3, ctx.r3.u32, 0, ctx.f1.f64', '8245E698': EV % '4, ctx.r3.u32, 0, 0.0',
      '8245E890': EV % '5, ctx.r3.u32, 0, 0.0'}
PRE = ('extern void smwos_webmon_built(uint8_t*, uint32_t); extern void smwos_webmon_gone(uint8_t*, uint32_t); '
       'extern void smwos_webmon_event(uint8_t*, int, uint32_t, uint32_t, double);')
MARK = 'REX_FUNC_PROLOGUE();'
done = set()
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    if not any('DEFINE_REX_FUNC(sub_%s) {' % fn in t for fn in AT): continue
    new = re.sub(re.escape(A0) + r'.*?' + re.escape(A1), '', t)
    for fn, call in AT.items():
        a = new.find('DEFINE_REX_FUNC(sub_%s) {' % fn)
        if a < 0: continue
        done.add(fn)
        if OFF: continue
        e = new.index('\n}', a); body = new[a:e]
        assert body.count(MARK) == 1, fn
        body = body.replace(MARK, MARK + A0 + call + A1)
        if fn == '828BFDB0':
            out = '\nloc_828BFEF4:'; assert body.count(out) == 1
            body = body.replace(out, out + A0 + EV % '1, ctx.r3.u32, 0, 0.0' + A1)
        new = new[:a] + A0 + PRE + A1 + body + new[e:]
    assert new.count('\n') == t.count('\n')
    if new != t: open(path, 'w', encoding='utf-8', newline='').write(new); print('changed', os.path.basename(path))
assert done == set(AT), set(AT) - done
print(len(done), 'functions', 'off' if OFF else 'on')

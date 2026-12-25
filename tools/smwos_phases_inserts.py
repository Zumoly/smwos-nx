#!/usr/bin/env python3
"""smwos-nx: times each call in the game's frame function and its caller (app/src/smwos_phases.h). Idempotent; run again
after a codegen, after smwos_cheats_inserts.py.   python tools/smwos_phases_inserts.py [app/generated]"""
import glob, os, re, sys
G = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
TAG = '// smwos-nx (tools/smwos_phases_inserts.py)'
FUNCS = {'828A8828': 0, '826A4748': 120}  # first index
CALL = re.compile(r'(__imp__sub_([0-9A-F]{8})\(ctx, base\);|REX_CALL_INDIRECT_FUNC_AT\(0x[0-9A-F]+, (\d+), ctr\.u32\);)')
done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read(); new = t
    for fn, first in FUNCS.items():
        a = new.find('DEFINE_REX_FUNC(sub_%s) {' % fn)
        if a < 0: continue
        done += 1
        b = new.index('\n}', a); body = new[a:b]
        if 'SMWOS_PHASE' in body: continue
        nl = '\r\n' if '\r\n' in body else '\n'; n = [first]
        def put(m):
            i = n[0]; n[0] += 1
            return '{ SMWOS_PHASE(%d, 0x%su); %s }' % (i, m[2] or '%08X' % int(m[3]), m[1])
        body = CALL.sub(put, body)
        assert n[0] - first <= (120 if first == 0 else 40), n
        if first == 0:
            k = body.index('REX_FUNC_PROLOGUE();') + len('REX_FUNC_PROLOGUE();')
            body = body[:k] + nl + '\tsmwos_phases_frame();  ' + TAG + body[k:]
        pre = '#include "../src/smwos_phases.h"  ' + TAG + nl + 'extern void smwos_phases_frame();' + nl
        new = new[:a] + pre + body + new[b:]
        print(fn, n[0] - first, 'calls')
    if new != t: open(path, 'w', encoding='utf-8', newline='').write(new); print('changed', os.path.basename(path))
assert done == len(FUNCS), done
# sub_82963600 runs jobs: where it has counted one off (r9: the running jobs left in its group), the waiters are told.
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    a = t.find('DEFINE_REX_FUNC(sub_82963600) {')
    if a < 0: continue
    b = t.index('\n}', a); body = t[a:b]
    if 'smwos_job_group_done' in body: break
    nl = '\r\n' if '\r\n' in body else '\n'
    for loop in ('829636DC', '82963798'):
        k = body.index('if (!cr0.eq) goto loc_%s;' % loop); out = 'REX_LOOP_OUT(ll_r9, ctx.r9);'
        k = body.index(out, k) + len(out)
        body = body[:k] + nl + '\tif (ctx.r9.s32 == 0) smwos_job_group_done();  ' + TAG + body[k:]
    t = t[:a] + 'extern void smwos_job_group_done();  ' + TAG + nl + body + t[b:]
    open(path, 'w', encoding='utf-8', newline='').write(t); print('changed', os.path.basename(path))

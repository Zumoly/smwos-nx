#!/usr/bin/env python3
"""smwos-nx: puts the calls of app/src/smwos_cheats.cpp into the generated functions. Idempotent; run again after a
codegen.   python tools/smwos_cheats_inserts.py [app/generated]"""
import glob, os, re, sys
G = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
TAG = '// smwos-nx (tools/smwos_cheats_inserts.py)'
W = 'if (g_smwos_cheats_watch.load(std::memory_order_relaxed)) [[unlikely]] '
D = '#include <atomic>\nextern std::atomic<uint32_t> g_smwos_cheats_watch;  %s\n' % TAG
# function: (before it, first line of its body, the label it goes after; none: the start)
JOBS = {
  '828A8828': ('extern void smwos_cheats_tick(PPCContext&, uint8_t*);  %s\n' % TAG, 'smwos_cheats_tick(ctx, base);'),
  '8256E1D0': (D + 'extern void smwos_cheats_health(PPCContext&, uint8_t*);\n', W + 'smwos_cheats_health(ctx, base);'),
  '82591BF0': (D + 'extern void smwos_cheats_hit(PPCContext&, uint8_t*);\n', W + 'smwos_cheats_hit(ctx, base);', 'loc_825928D0:'),
  '82519CB8': (D + 'extern void smwos_cheats_experience(PPCContext&);\n', W + 'smwos_cheats_experience(ctx);'),
}
USES = {'82591BF0': (('r27', 'r19', 'r16'), ('r19',))}  # registers above r13 the hook reads and writes (src/smwos_cheats.cpp)
def handed(fn, call, body):
    """The register diet keeps r14-r31 in locals: what the hook reads goes into ctx, what it writes comes back."""
    reads, writes = USES.get(fn, ((), ()))
    loc = [r for r in reads if re.search(r'^\t(?:PPC\w+) %s\{\}' % r, body, re.M)]
    if not loc: return call
    head, stmt = call.rsplit('smwos_', 1)  # the call itself, not the watch word in front
    save = ' '.join('const auto smwos_%s = ctx.%s; ctx.%s = %s;' % (r, r, r, r) for r in loc)
    back = ' '.join('%s = ctx.%s;' % (r, r) for r in loc if r in writes) + ' ' + ' '.join('ctx.%s = smwos_%s;' % (r, r) for r in loc)
    return '%s{ %s smwos_%s %s }' % (head, save, stmt, back)
done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    new = t
    for fn, (pre, call, *at) in JOBS.items():
        head = 'DEFINE_REX_FUNC(sub_%s) {' % fn
        a = new.find(head)
        if a < 0: continue
        done += 1
        end = new.index('\n}', a)
        if 'smwos_cheats' in new[a:end]: continue
        nl = '\r\n' if '\r\n' in new[a:end] else '\n'
        mark = at[0] if at else 'REX_FUNC_PROLOGUE();'
        assert new.count(nl + mark + nl if at else mark, a, end) == 1, fn
        k = new.index(nl + mark + nl, a) + len(nl + mark) if at else new.index(mark, a) + len(mark)
        assert k < end
        new = new[:a] + pre.replace('\n', nl) + new[a:k] + nl + '\t' + handed(fn, call, new[a:end]) + '  ' + TAG + new[k:]
    if new != t:
        open(path, 'w', encoding='utf-8', newline='').write(new)
        print('changed', os.path.basename(path))
assert done == len(JOBS), done
print(done, 'functions')

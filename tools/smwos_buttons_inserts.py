#!/usr/bin/env python3
"""smwos-nx: puts the calls of app/src/smwos_buttons.cpp into the generated functions. Idempotent; run again after a
codegen. Everything goes on a line that is there already, so no line moves (the PGO profile goes by line numbers).
  python tools/smwos_buttons_inserts.py [app/generated]"""
import glob, os, sys
G = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
TAG = '  // smwos-nx (tools/smwos_buttons_inserts.py)'
# function: (the prototype, the line, what goes: 'after' it or 'before' it, the text)
JOBS = {
  '825E82A8': ('extern void smwos_buttons_text(PPCContext&, uint8_t*, uint32_t);', '\t{ REX_CARD_FLUSH_G(); sub_8291B450(ctx, base); } REX_R1_ASSUMED();',
               'before', '\tsmwos_buttons_text(ctx, base, r25.u32 & 255); '),
  '825C04F0': ('extern void smwos_buttons_draw_wide(PPCContext&, uint8_t*);', '\tREX_MUSTTAIL return __imp__sub_825B9A90(ctx, base);',
               'before', '\tif ((REX_LOAD_D_U32(ctx.r3.u32, 340) | 1) == 7) [[unlikely]] { smwos_buttons_draw_wide(ctx, base); return; } '),
}
done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    new = t
    for fn, (proto, line, where, text) in JOBS.items():
        head = 'DEFINE_REX_FUNC(sub_%s) {' % fn
        a = new.find(head)
        if a < 0: continue
        done += 1
        end = new.index('\n}', a)
        if 'smwos_buttons' in new[a:end]: continue
        assert new.count(line, a, end) == 1, fn
        k = new.index(line, a)
        put = line + text if where == 'after' else text + line.lstrip('\t')
        new = new[:a] + proto + ' ' + new[a:k] + put + TAG + new[k + len(line):]
    if new != t:
        open(path, 'w', encoding='utf-8', newline='').write(new)
        print('changed', os.path.basename(path))
assert done == len(JOBS), done
print(done, 'functions')

#!/usr/bin/env python3
"""smwos-nx: for a wall run's web that stays on Spider-Man for good (the user, 2026-12-30). It does NOT fix that report:
on the console the webs still stay (docs/smwos-notes.md). It covers only a pack without kill_web. Idempotent; run again after a
codegen.   python tools/smwos_webs_inserts.py [app/generated]
sub_828BFD08(web shooter, id, f1 = seconds) runs the script function kill_web(uint,num), whose handle is at +24. Only 8 of
the 94 packs with the web shooter's script have that function (MEGACITY, the free city, is one; the missions' ACT1_PRELUDE is
not): there the handle is -1, the game's code returns without a word, its caller forgets the id and the web is never removed.
kill_webs(num) (+20, sub_828BFC58) is in all 94 and does the same to every web of the shooter: it takes over there."""
import glob, os, sys
G = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
TAG = '// smwos-nx (tools/smwos_webs_inserts.py)'
HEAD = 'DEFINE_REX_FUNC(sub_828BFD08) {'
MARK = 'REX_FUNC_PROLOGUE();'
PRE = 'DECLARE_REX_FUNC(sub_828BFC58);  %s\n' % TAG
CALL = 'if (REX_LOAD_D_U32(ctx.r3.u32, 24) == 0xFFFFFFFFu) [[unlikely]] { __imp__sub_828BFC58(ctx, base); return; }'
done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    a = t.find(HEAD)
    if a < 0: continue
    done += 1
    end = t.index('\n}', a)
    if TAG in t[a:end]: continue
    nl = '\r\n' if '\r\n' in t[a:end] else '\n'
    assert t.count(MARK, a, end) == 1
    k = t.index(MARK, a) + len(MARK)
    open(path, 'w', encoding='utf-8', newline='').write(t[:a] + PRE.replace('\n', nl) + t[a:k] + nl + '\t' + CALL + '  ' + TAG + t[k:])
    print('changed', os.path.basename(path))
assert done == 1, done
print(done, 'function')

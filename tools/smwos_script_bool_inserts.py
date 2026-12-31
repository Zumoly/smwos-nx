#!/usr/bin/env python3
"""smwos-nx: the game's script engine tests its yes/no values exactly (sub_82977B08, the script interpreter). Idempotent; run
again after a codegen.   python tools/smwos_script_bool_inserts.py [app/generated] [--off]
Some script operations (== of two uints or handles) leave the integer 1 for "yes" on the script's stack, and the branch after
them loads it as a float and compares it with 0.0. As a float those bits are 1.4e-45, a denormal: not 0 on the console it was
made for, whose scalar float unit keeps denormals. The Switch build runs all game code in the flush mode
(BLUR_FPCR_ONE_MODE), where the load gives 0: "yes" became "no". So kill_web(uint,num) never found the web it was to remove, and
every wall run's web stayed on Spider-Man (the user, 2026-12-30/31). The loads in front of the interpreter's compares go
through SingleToDoublePure, which is exact in either mode. On the lines that are there: the PGO profile goes by line."""
import glob, os, re, sys
A = [a for a in sys.argv[1:] if a != '--off']; OFF = '--off' in sys.argv
G = A[0] if A else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
HEAD, TAG = 'DEFINE_REX_FUNC(sub_82977B08) {', '  // smwos-nx (tools/smwos_script_bool_inserts.py)'
LOAD = re.compile(r'= double\((REX_LOAD(?:_D)?)_F32\((.*)\)\);$')


def body(text, where, want):
    """The compares in text[where] made exact; as many lines after as before."""
    nl = '\r\n' if '\r\n' in text else '\n'
    L = text.split(nl)
    L = [re.sub(r'rex::ppc::SingleToDoublePure\((REX_LOAD(?:_D)?)_U32\((.*)\)\);$', r'double(\1_F32(\2));', l[:-len(TAG)]) if l.endswith(TAG) else l for l in L]
    n = 0
    for i, l in enumerate(L):
        m = re.search(r'cr6\.compare\((\S+)\.f64, (\S+)\.f64\);', l)
        if not m or OFF: continue
        got = 0
        for reg in m.groups():
            if reg == 'f30': got += 1; continue           # 0.0 for the whole function
            for k in range(i - 1, i - 12, -1):
                if L[k].lstrip().startswith(reg + '.f64 ='):
                    if not L[k].endswith(TAG):
                        assert LOAD.search(L[k]), L[k]
                        L[k] = LOAD.sub(r'= rex::ppc::SingleToDoublePure(\1_U32(\2));', L[k]) + TAG
                    got += 1; break
        assert got == 2, (where, i, l)
        n += 1
    assert OFF or n == want, (where, n)
    print(n, 'compares', 'off' if OFF else 'on', where)
    return nl.join(L)


def save(path, old, new):
    assert new.count('\n') == old.count('\n')
    if new != old: open(path, 'w', encoding='utf-8', newline='').write(new); print('changed', os.path.basename(path))


done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    a = t.find(HEAD)
    if a < 0: continue
    e = t.index('\n}', a)
    save(path, t, t[:a] + body(t[a:e], 'in ' + os.path.basename(path), 16) + t[e:]); done += 1
# The localized copy of the interpreter (tools/localize_native.py), the one the Switch build runs: its statements twice
# (f_* and o_*). None in a build without the copies.
hot = os.path.join(G, 'hot', 'n_82977B08.h')
if os.path.exists(hot):
    t = open(hot, encoding='utf-8', newline='').read()
    save(hot, t, body(t, 'in hot/n_82977B08.h', 32)); done += 1
assert done >= 1, done

"""smwos-nx: each bound Renut hook's parameter count against the argument registers (r3-r10) its function reads in
this game (arg_regs_compare.py's entry_reads on app/generated). Flags a function that reads a register past the
hook's last parameter (an argument the hook does not take) or reads fewer than the hook takes."""
import glob, os, re, sys
sys.path.insert(0, 'tools')
from renut_sigmatch import load_tree
import reg_liveness as rl
from arg_regs_compare import entry_reads
T = load_tree('app/generated')
src = {}
for f in glob.glob('app/src/renut_engine/gpu/**/*.cpp', recursive=True):
    src[f] = open(f, encoding='utf-8', errors='replace').read()
alltext = '\n'.join(src.values())
def nparams(fn):
    m = re.search(r'\b(?:u32|void|int|bool|u64|f32|float)\s+' + re.escape(fn) + r'\s*\(([^)]*)\)\s*\{', alltext, re.S)
    if not m: return None
    p = m.group(1).strip()
    if not p or p == 'void': return 0
    return len([x for x in p.split(',') if x.strip()])
for f, t in src.items():
    for m in re.finditer(r'^BANJO_RENUT_HOOK(?:_SHARED)?\((sub_[0-9A-F]{8}), (\w+)\)', t, re.M):
        sub, fn = m.groups()
        if sub not in T: print('MISSING', sub, fn); continue
        n = nparams(fn)
        reads = entry_reads(T[sub][4])
        hi = max([i for i in range(3, 11) if reads & rl.R(i)] or [2]) - 2
        fl = any(reads & rl.F(i) for i in range(1, 14))
        if n is None: print('?', sub, fn, 'reads r3..r%d' % (hi + 2)); continue
        if hi != n and not (fl):
            print('%-6s %s %-45s params=%d reads=%d' % ('MORE' if hi > n else 'less', sub, fn, n, hi))

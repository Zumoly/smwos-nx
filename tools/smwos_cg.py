#!/usr/bin/env python3
"""smwos-nx: call graph of the generated tree, for placing hooks by hand.
  python tools/smwos_cg.py callers NAME...   (NAME = sub_XXXXXXXX or __imp__Import)
  python tools/smwos_cg.py callees sub_X...
  python tools/smwos_cg.py size sub_X..."""
import glob, os, re, sys, pickle

DEF = re.compile(r'^DEFINE_REX_FUNC\((sub_[0-9A-F]{8})\) \{$')
CALL = re.compile(r'\b(sub_[0-9A-F]{8}|__imp__\w+)\(ctx, base\)')
INSN = re.compile(r'^\t// [a-z]')
CACHE = 'out/smwos_cg.pickle'


def build(gen='app/generated'):
    if os.path.exists(CACHE):
        return pickle.load(open(CACHE, 'rb'))
    callees, size = {}, {}
    for path in glob.glob(os.path.join(gen, '*_recomp.*.cpp')):
        cur = None
        for line in open(path, encoding='utf-8', errors='replace'):
            m = DEF.match(line)
            if m:
                cur = m.group(1); callees[cur] = []; size[cur] = 0; continue
            if cur is None:
                continue
            if INSN.match(line):
                size[cur] += 1
            for c in CALL.findall(line):
                c = c[7:] if c.startswith("__imp__sub_") else c
                if c != cur:
                    callees[cur].append(c)
    pickle.dump((callees, size), open(CACHE, 'wb'))
    return callees, size


def main():
    callees, size = build()
    cmd, names = sys.argv[1], sys.argv[2:]
    if cmd == 'callers':
        for n in names:
            r = sorted({f for f, cs in callees.items() if n in cs})
            print(n, len(r), ' '.join(f'{f}({size[f]})' for f in r[:60]))
    elif cmd == 'callees':
        for n in names:
            seen = []
            for c in callees.get(n, []):
                if c not in seen:
                    seen.append(c)
            print(n, f'n={size.get(n)}', ' '.join(f'{c}({size.get(c, "imp")})' for c in seen))
    elif cmd == 'size':
        for n in names:
            print(n, size.get(n))


if __name__ == '__main__':
    main()

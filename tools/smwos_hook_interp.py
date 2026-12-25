#!/usr/bin/env python3
"""smwos-nx (2026-12-16): places the Renut hooks xdk_sigmatch.py could not, by the Direct3D library's link order.
The XDK links D3D in the same order in every game of nearby XDK builds, so a hook's distance from the nearest hook found
exactly (an anchor) in the table's game is about the same here. For each hook not found, take the anchors below and
above it, predict its address from the lower anchor's distance, and pick the generated function that starts nearest to
the prediction with an instruction count close to the table's. A lead, checked by hand for the ones that matter.

  python tools/smwos_hook_interp.py TABLE.json FOUND.txt [--out out/renut_map/interp.txt]
FOUND.txt is xdk_sigmatch.py find's output for that table ("NAME ADDR" or "NAME not found")."""
import argparse, glob, json, os, re, bisect

DEF = re.compile(r'^DEFINE_REX_FUNC\(sub_([0-9A-F]{8})\) \{$')
INSN = re.compile(r'^\t// [a-z]')


def sizes(gen):
    out = {}
    for path in glob.glob(os.path.join(gen, '*_recomp.*.cpp')):
        cur = None
        for line in open(path, encoding='utf-8', errors='replace'):
            m = DEF.match(line)
            if m:
                cur = int(m.group(1), 16); out[cur] = 0; continue
            if cur is not None and INSN.match(line):
                out[cur] += 1
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('table'); ap.add_argument('found'); ap.add_argument('--gen', default='app/generated')
    ap.add_argument('--out', default=None)
    a = ap.parse_args()
    t = json.load(open(a.table))
    found = {}
    for line in open(a.found):
        p = line.split()
        if len(p) >= 2 and re.fullmatch(r'[0-9A-F]{8}', p[1]):
            found[p[0]] = int(p[1], 16)
    sz = sizes(a.gen)
    starts = sorted(sz)
    anchors = sorted((int(t[n]['address'], 16), found[n]) for n in found if n in t)
    ref = [x[0] for x in anchors]
    lines = []
    for name, e in sorted(t.items(), key=lambda kv: int(kv[1]['address'], 16)):
        if name in found:
            continue
        A = int(e['address'], 16); n = e['instructions']
        i = bisect.bisect_left(ref, A)
        lo = anchors[i - 1] if i > 0 else None
        hi = anchors[i] if i < len(anchors) else None
        cands = []
        for anc in (lo, hi):
            if not anc:
                continue
            pred = anc[1] + (A - anc[0])
            j = bisect.bisect_left(starts, pred)
            for k in range(max(0, j - 6), min(len(starts), j + 6)):
                s = starts[k]
                d = abs(s - pred)
                dn = abs(sz[s] - n)
                cands.append((d + 16 * dn, s, sz[s], d))
        cands.sort()
        best = cands[0] if cands else None
        second = cands[1] if len(cands) > 1 and cands[1][1] != best[1] else (cands[2] if len(cands) > 2 else None)
        if best:
            ok = 'EXACT' if best[0] == 0 else ('size' if sz[best[1]] == n else 'near')
            lines.append(f'{name:55s} {best[1]:08X} n={best[2]}/{n} dist={best[3]} {ok}'
                         + (f'  next {second[1]:08X} n={second[2]}' if second else ''))
        else:
            lines.append(f'{name:55s} none')
    text = '\n'.join(lines) + '\n'
    if a.out:
        open(a.out, 'w').write(text)
    print(text)


if __name__ == '__main__':
    main()

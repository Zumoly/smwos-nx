#!/usr/bin/env python3
"""smwos-nx (2026-12-16): moves Renut's hook table (app/src/renut_engine/gpu/d3d/hooks/*.cpp, at Beautiful Katamari's
addresses, XDK 2.0.5632) to Spider-Man: Web of Shadows (XDK 2.0.6995). Sources, in this order:
  1. tools/smwos_hook_map.txt (by hand; `-` = leave unhooked);
  2. the state tables: SetRenderStateHook<i> / GetRenderStateHook<i> / Set/GetSamplerStateHook<i> take record i of this
     game's tables (render 0x82D53378, 101 records; sampler 0x82D53838, 20 records; {getter, setter, default});
  3. xdk_sigmatch.py exact hits (out/renut_map/sig_6534.txt, then 6274, then 5632);
  4. the link-order leads accepted by size and distance (out/renut_map/interp_acc.txt).
Anything else becomes BANJO_RENUT_UNHOOKED_*. Two hooks on one address: the second is left unhooked.
  python tools/smwos_hook_remap.py [--dry-run]"""
import glob, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOOKS = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu', 'd3d', 'hooks')
LINE = re.compile(r'^(\s*)BANJO_RENUT_(UNHOOKED_)?(HOOK|HOOK_SHARED|HOOK_RAW|HOOK_RAW_SHARED)\((sub_[0-9A-F]{8})([,)])(.*)$')
RENDER, RENDER_N, SAMPLER, SAMPLER_N = 0x82D53378, 101, 0x82D53838, 20


def main():
    dry = '--dry-run' in sys.argv
    img = open(os.path.join(ROOT, 'out', 'renut_image.bin'), 'rb').read()
    word = lambda a: struct.unpack_from('>I', img, a - 0x82000000)[0]
    hand = {}
    for l in open(os.path.join(ROOT, 'tools', 'smwos_hook_map.txt'), encoding='utf-8'):
        if l.strip() and not l.startswith('#'):
            p = l.split(None, 2)
            hand[p[0]] = (p[1], p[2].strip() if len(p) > 2 else '')
    exact = {}
    for x in (6534, 6274, 5632):
        for l in open(os.path.join(ROOT, 'out', 'renut_map', f'sig_{x}.txt')):
            p = l.split()
            if len(p) >= 2 and re.fullmatch(r'[0-9A-F]{8}', p[1]):
                exact.setdefault(p[0], (p[1], f'xdk_sigmatch exact in the {x} table'))
    lead = {}
    for l in open(os.path.join(ROOT, 'out', 'renut_map', 'interp_acc.txt')):
        p = l.split()
        if len(p) >= 4:
            lead[p[0]] = (p[1], f'link-order lead from the 6534 table ({p[2]}, {p[3]})')
    used, report = {}, []
    for path in sorted(glob.glob(os.path.join(HOOKS, '*.cpp'))):
        src = open(path, encoding='utf-8').read().split('\n')
        out = []
        for line in src:
            cr = '\r' if line.endswith('\r') else ''
            line = line[:-1] if cr else line
            m = LINE.match(line)
            if not m:
                out.append(line + cr); continue
            if False:
                out.append(line); continue
            indent, unhooked, kind, sub, sep, rest = m.groups()
            if unhooked:
                out.append(line + cr); continue
            cm = re.search(r'//\s*(\S+)', rest)
            name = cm.group(1) if cm else '?'
            code = rest.split('//')[0]
            new = why = None
            st = re.search(r'(Set|Get)(Render|Sampler)StateHook<(\d+)>', code)
            if name in hand or sub in hand:
                new, why = hand[name] if name in hand else hand[sub]
                if new == '-':
                    new = None
            elif st:
                i = int(st.group(3)); render = st.group(2) == 'Render'
                base, n = (RENDER, RENDER_N) if render else (SAMPLER, SAMPLER_N)
                if i < n:
                    new = '%08X' % word(base + 12 * i + (1 if st.group(1) == 'Set' else 0) * 4)
                    why = f'{st.group(2).lower()} state {i} {st.group(1).lower()}ter (state table 0x{base:08X})'
            elif name in exact:
                new, why = exact[name]
            elif name in lead:
                new, why = lead[name]
            head = rest.split('  // katamari-nx:')[0]
            if new and new in used:
                report.append(f'DUP {name} {new} (already {used[new]})'); new = None
            if new:
                used[new] = name
                out.append(f'{indent}BANJO_RENUT_{kind}(sub_{new}{sep}{head}  // smwos-nx: Katamari {sub}, {why}' + cr)
                report.append(f'HOOK {name} {sub} -> {new} {why}')
            else:
                out.append(f'{indent}BANJO_RENUT_UNHOOKED_{kind}({sub}{sep}{head}  // smwos-nx: not placed in this game' + cr)
                report.append(f'UNHOOKED {name} {sub}')
        if not dry:
            open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
    os.makedirs(os.path.join(ROOT, 'out', 'renut_map'), exist_ok=True)
    open(os.path.join(ROOT, 'out', 'renut_map', 'remap_report.txt'), 'w').write('\n'.join(report) + '\n')
    print(sum(r.startswith('HOOK') for r in report), 'hooked,', sum(r.startswith('UNHOOKED') for r in report),
          'unhooked,', sum(r.startswith('DUP') for r in report), 'duplicates')


if __name__ == '__main__':
    main()

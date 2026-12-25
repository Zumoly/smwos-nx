#!/usr/bin/env python3
"""smwos-nx (2026-12-16): rewrites Renut's device offsets from Beautiful Katamari's layout (XDK 2.0.5632) to Spider-Man:
Web of Shadows' (XDK 2.0.6995). Every line katamari-nx rewrote carries `katamari-nx: <N&B>-><Katamari>` pairs: the
N&B title update 3 value (XDK 2.0.7978) is mapped through this game's zones (docs/smwos-notes.md, "The device layout")
and replaces the Katamari literal. Lines without that note are listed for a look by hand (--list-unannotated).
  python tools/smwos_device_offsets.py [--dry-run]"""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GPU = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu')
PAIR = re.compile(r'(0x[0-9A-Fa-f]+|\d+)->(0x[0-9A-Fa-f]+|\d+)')
NUM = re.compile(r'(?<![0-9A-Za-z_.])(0x[0-9A-Fa-f]+|\d+)((?:u|U)?)(?![0-9A-Za-z_.])')

# N&B title update 3 -> this game (evidence in docs/smwos-notes.md).
ZONES = [
    (0, 10943, 0),         # the same (fence 10908, flags 10940/10942)
    (10944, 11827, -4),    # VertexDeclaration 11824 -> 11820 (SetVertexDeclaration 82AB4630)
    (11828, 13207, -8),    # XenonGpu_Initialize 11832 -> 11824, IndexBuffer 12444 -> 12436, DepthStencil 12464 -> 12456,
                           # PixelShader 12700 -> 12692, TileCount 12756 -> 12748, tiling Flags 13196 -> 13188
    (13208, 16800, 0),     # tiling ClearZ / ClearStencil 13216 / 13220, InKickOff 13232, PresentInterval 13596,
                           # critical sections 14944 / 14972, SwapCount 16560, 16708
    (21500, 21699, 0),     # the -1 words 21560 / 21564, perf frequency 21588 / 21592 (device init 82ACD8A8)
    (23300, 24063, -48),   # gamma 23952 / 23956 -> 23904 / 23908 (SetGammaRamp), BehaviorFlags 23980 -> 23932
    (24064, 24064, 0),     # the device allocation 0x5E00 (Direct3D_CreateDevice `li r3,24064`)
]
SPECIAL = {11776: 11776, 11780: 11780}  # delta-compare chunk boundaries (64-byte), not fields: kept before VertexDeclaration


def ours(nb):
    if nb in SPECIAL:
        return SPECIAL[nb]
    for lo, hi, d in ZONES:
        if lo <= nb <= hi:
            return nb + d
    return None


def main():
    dry = '--dry-run' in sys.argv
    report, problems = [], []
    for path in sorted(glob.glob(os.path.join(GPU, '**', '*.*'), recursive=True)):
        if not path.endswith(('.cpp', '.h', '.inc')):
            continue
        raw = open(path, encoding='utf-8', newline='').read()
        if 'katamari-nx' not in raw:
            continue
        nl = '\r\n' if '\r\n' in raw else '\n'
        lines = raw.split(nl)
        changed = False
        for i, line in enumerate(lines):
            k = line.find('katamari-nx:')
            if k < 0 or 'smwos-nx:' in line:
                continue
            pairs = []
            for a, b in PAIR.findall(line[k:]):
                x, y = int(a, 0), int(b, 0)
                if x >= 0x82000000 or y >= 0x82000000:
                    continue
                pairs.append((x, y, b.lower().startswith('0x')))
            if not pairs:
                continue
            cut = line.find('//')
            head, tail = (line, '') if cut < 0 else (line[:cut], line[cut:])
            what = []
            mapping = {}
            for x, y, hexa in pairs:
                z = ours(x)
                if z is None:
                    problems.append(f'{os.path.relpath(path, GPU)}:{i + 1}: N&B {x} has no zone: {line.strip()[:110]}')
                    continue
                mapping[y] = z
            def sub(m):
                s, suf = m.group(1), m.group(2)
                v = int(s, 0)
                if v in mapping and mapping[v] != v:
                    z = mapping[v]
                    what.append(f'{s}->{("0x%X" % z) if s.lower().startswith("0x") else z}')
                    return (('0x%X' % z) if s.lower().startswith('0x') else str(z)) + suf
                return m.group(0)
            new_head = NUM.sub(sub, head)
            if new_head != head:
                lines[i] = new_head + tail + ('' if tail else '  //') + ' (smwos-nx: ' + ', '.join(what) + ')'
                changed = True
                report.append(f'{os.path.relpath(path, GPU)}:{i + 1}: {", ".join(what)}')
        if changed and not dry:
            open(path, 'w', encoding='utf-8', newline='').write(nl.join(lines))
    out = os.path.join(ROOT, 'out', 'renut_map', 'smwos_offsets_report.txt')
    open(out, 'w', encoding='utf-8').write('\n'.join(report + ['', '# problems:'] + problems) + '\n')
    print(f'{len(report)} lines rewritten, {len(problems)} problems; {out}')
    for p in problems:
        print('  ' + p)


if __name__ == '__main__':
    main()

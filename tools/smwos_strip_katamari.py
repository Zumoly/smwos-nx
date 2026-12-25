#!/usr/bin/env python3
"""smwos-nx (2026-12-16): empties the base's Katamari-only lists (porting-a-360-game-prompt.md, step 1).
Comment lines (#...) and section headers are kept; every entry line goes. Run once on a fresh copy of the base."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LISTS = [
    'app/src/cpu/hot/hand.txt', 'app/src/cpu/hot/localized.txt', 'app/src/cpu/hot/localized_bulk.txt',
    'app/src/cpu/hot/prefetch_ahead.txt', 'app/src/cpu/hot/silent_stores.txt',
    'app/indirect_no_cache.txt', 'app/indirect_promotions.txt',
    'app/config/hot_edges.txt', 'app/config/hot_functions.txt',
]
for rel in LISTS:
    p = os.path.join(ROOT, rel)
    if not os.path.exists(p):
        continue
    lines = open(p, encoding='utf-8').read().splitlines()
    keep = [l for l in lines if not l.strip() or l.lstrip().startswith('#') or l.lstrip().startswith('[')]
    keep.insert(0, '# smwos-nx: Katamari\'s entries removed (2026-12-16); this game\'s come from its own runs.')
    open(p, 'w', encoding='utf-8', newline='\n').write('\n'.join(keep) + '\n')
    print(rel, len(lines), '->', len(keep))

open(os.path.join(ROOT, 'app/config/renut_funcs.toml'), 'w', newline='\n').write(
    '# smwos-nx: named functions and function boundaries of Spider-Man: Web of Shadows (docs/smwos-notes.md).\n'
    '[functions]\n')
open(os.path.join(ROOT, 'app/overrides.toml'), 'w', newline='\n').write(
    '# smwos-nx: function boundaries found by the analysis tools (tools/pointer_fixpoint.py, '
    'tools/runtime_gap_resolver.py) and jump tables, each with its evidence.\n'
    'indirect_calls = []\n\n[functions]\n')

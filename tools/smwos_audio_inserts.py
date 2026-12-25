#!/usr/bin/env python3
"""smwos-nx: puts the native audio loops (app/src/cpu/smwos_audio_native.h) into the generated functions. Idempotent; run
again after a codegen.   python tools/smwos_audio_inserts.py [app/generated]"""
import glob, os, re, sys
G = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'app', 'generated')
TAG = '// smwos-nx (tools/smwos_audio_inserts.py)'
MIX = '''#if SMWOS_AUDIO_NATIVE  %s
	{
		const uint32_t smwos_s = l_r11.u32 - 32, smwos_d = l_r10.u32 - 48, smwos_n = smwos_audio::MixTurns(smwos_s, l_r3.u32);
		if (smwos_audio::MixOk(smwos_s, smwos_d, smwos_n)) {
			SMWOS_AUDIO_CARDS(smwos_d, smwos_n * 64);
			%s
			goto smwos_%s;
		}
	}
#endif
'''
def label(n): return '#if SMWOS_AUDIO_NATIVE\nsmwos_%s:;\n#endif\n' % n
CONST = MIX % (TAG, 'ctx.fpscr.enableFlushMode(); const float32x4_t smwos_g = smwos_audio::Gain(l_v0.f32); smwos_audio::MixRun<false>(REX_RAW_ADDR(smwos_d), REX_RAW_ADDR(smwos_s), smwos_n, smwos_g, smwos_g, smwos_g, smwos_g, smwos_g);', 'mix_const')
RAMP = MIX % (TAG, 'ctx.fpscr.enableFlushMode(); smwos_audio::MixRun<true>(REX_RAW_ADDR(smwos_d), REX_RAW_ADDR(smwos_s), smwos_n, smwos_audio::Gain(l_v11.f32), smwos_audio::Gain(l_v0.f32), smwos_audio::Gain(l_v13.f32), smwos_audio::Gain(l_v12.f32), smwos_audio::Gain(l_v63.f32));', 'mix_ramp')
BIQ = '''#if SMWOS_AUDIO_NATIVE  %s
	if (ctx.r11.u32 + uint64_t(ctx.r6.u32) * 4 <= ctx.r4.u32 || ctx.r11.u32 >= ctx.r4.u32 + 16u) {
		smwos_audio::Biquad smwos_b{float(ctx.f0.f64), float(ctx.f11.f64), float(ctx.f13.f64), float(ctx.f10.f64)};
		SMWOS_AUDIO_CARDS(ctx.r11.u32, ctx.r6.u32 * 4);
		smwos_audio::BiquadRun(REX_RAW_ADDR(ctx.r11.u32), ctx.r6.u32, REX_RAW_ADDR(ctx.r4.u32), smwos_b);
		ctx.f0.f64 = smwos_b.f0; ctx.f12.f64 = smwos_b.f0; ctx.f11.f64 = smwos_b.f11;
		ctx.f13.f64 = smwos_b.f13; ctx.f10.f64 = smwos_b.f10;
		ctx.r11.u64 = ctx.r11.u32 + ctx.r6.u32 * 4;
		REX_STORE_D_U32(REX_SD(ctx.r5.u32), 0, ctx.r11.u32);
		goto loc_82A687DC;
	}
#endif
''' % TAG
RES = '''#if SMWOS_AUDIO_NATIVE  %s
	if (ctx.r11.u32 + uint64_t(ctx.r9.u32) * (uint64_t(ctx.r7.u32) * 4 + 4) <= 0xFFFFFFFFull) {
		SMWOS_AUDIO_CARDS(ctx.r10.u32, ctx.r7.u32 * 16);
		smwos_audio::ResampleRun(REX_RAW_ADDR(ctx.r10.u32), REX_RAW_ADDR(ctx.r8.u32), ctx.r11.u32, ctx.r9.u32, ctx.r7.u32);
		ctx.r10.u64 = ctx.r10.u32 + ctx.r7.u32 * 16;
		ctx.r11.u64 = ctx.r11.u32 + ctx.r9.u32 * ctx.r7.u32 * 4;
		ctx.r7.u64 = 0;
		goto loc_82A6C6BC;
	}
#endif
''' % TAG
# (function, line that must be there once in it, text, before or after it)
JOBS = {
  '82A68778': [('loc_82A687A4:\n', BIQ, 0)],
  '82A63050': [('loc_82A630AC:\n', CONST, 0), ('\tif (cr6.lt) goto loc_82A630AC;\n', label('mix_const'), 1),
               ('loc_82A63184:\n', RAMP, 0), ('\tif (cr6.lt) goto loc_82A63184;\n', label('mix_ramp'), 1)],
  '82A6C428': [('\tif (cr6.eq) goto loc_82A6C6BC;\n', RES, 1)],
}
def spell(text, body):
    """A register as the function spells it: ctx.rN, its own local rN (the register diet, 2026-12-24) or a leaf local l_rN."""
    plain = lambda r: re.search(r'^\t(?:PPC\w+) %s\{\}' % r, body, re.M)
    leaf = lambda r: re.search(r'^\tREX_LEAF_LOCAL\(\w+, l_%s, ' % r, body, re.M)
    text = re.sub(r'\bctx\.([rfv]\d+)\b', lambda m: m[1] if plain(m[1]) else m[0], text)
    def l(m):
        if leaf(m[1]): return m[0]
        assert plain(m[1]), m[0]
        return m[1]
    return re.sub(r'\bl_([rfv]\d+)\b', l, text)
done = 0
for path in glob.glob(os.path.join(G, 'renut_recomp.*.cpp')):
    t = open(path, encoding='utf-8', newline='').read()
    new = t
    for fn, jobs in JOBS.items():
        head = 'DEFINE_REX_FUNC(sub_%s) {' % fn
        a = new.find(head)
        if a < 0: continue
        b = new.index('\n}', a)
        body = new[a:b]
        done += 1
        if 'SMWOS_AUDIO_NATIVE' in body: continue
        nl = '\r\n' if '\r\n' in body else '\n'
        body = body.replace('\r\n', '\n')
        for anchor, text, after in jobs:
            assert body.count(anchor) == 1, (fn, anchor, body.count(anchor))
            text = spell(text, body)
            body = body.replace(anchor, anchor + text if after else text + anchor)
        new = new[:a] + '#include "../src/cpu/smwos_audio_native.h"  ' + TAG + nl + body.replace('\n', nl) + new[b:]
    if new != t:
        open(path, 'w', encoding='utf-8', newline='').write(new); print('written', os.path.basename(path))
assert done == 3, done

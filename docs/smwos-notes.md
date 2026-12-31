# Spider-Man: Web of Shadows port (smwos-nx): notes

Xbox 360 -> PC and Nintendo Switch with ReXGlue, on the ultimate base (renut_nx_ultimate_base origin/main f4ee8fea,
ports 794-795, copied 2026-12-16 with `git archive`). Port owner Zumoly. Game data is never committed or distributed.

## The game

- Title 41560815, media 638BF87A, version 0.0.0.1, one disc, no title update. `default.xex` 14.5 MB, image 16 MB at
  0x82000000, entry 0x82B15E38, PE name `spidermanxenon_SHIP_IT_final.pe` (Shaba Games / Activision).
- XDK 2.0.6995 (D3D9, D3DX9, XAPILIB 6995.1, XAUD, XMP, XONLINE, XNET, XGRAPHC, LIBCPMT). No hook table for this XDK in
  the base: the nearest are tools/xdk_2.0.6534_renut_sigs.json (Poker Smash) and 2.0.7978 notes (N&B update 3).
- Disc: `amalga.toc`, `packs/*.XEPACK` (596 files, 1.2 GB), `movies/*.bik` (Bink, 2.8 GB), `sound/` (1.4 GB),
  `game_shared.ini` (languages EN FR).
- The ISO is extracted from the .7z into `..\..\iso`, the disc files with tools/extract_iso.py into `app/assets`.

## Setup (2026-12-16)

- tools/pc_env.bat, cfg_host.bat, build_host.bat: this PC's toolchain (LLVM at C:/PROGRA~1/LLVM, VS 18 Build Tools,
  TEMP on G:), as R6V-NX's.
- Katamari's game layer taken out: tools/smwos_strip_katamari.py empties the hot lists, indirect promotions, hot
  edges / functions, prefetch rules, silent stores, overrides and renut_funcs; app/renut_config.toml keeps only the
  codegen keys that need no audit (the register diet and setjmp addresses wait for this game's audits);
  src/cpu/katamari_wmv_ffmpeg.cpp (hooks at Katamari's WMV decoder) out of the build. NRO name "Spider-Man: Web of
  Shadows", author Zumoly, 0.1.0, SD folder /switch/smwos-nx.

## Progress log

- 2026-12-16: tree, game, host SDK build.

## 2026-12-16 (session 1, continued)
- Renut bound to this game: hooks remapped by tools/smwos_hook_remap.py (311 hooked, 12 unhooked; hand map
  tools/smwos_hook_map.txt wins), device field offsets by tools/smwos_device_offsets.py (zones vs N&B, 132 lines).
- Guest data addresses (XDK 2.0.6995 D3D): render state table 0x82D53378, sampler 0x82D53838, format table 0x822253D0,
  full viewport 0x82225450, caps 0x82225750 (GetDeviceCaps 82AC2730), XDK qword 0x82D53A08, VdGlobalDevice import slot
  0x820011A4, HiZ owner word 0x82F7E85C (cleared in D3DResource_Destroy), XPhysicalAlloc sub_82B13588 no-large-pages
  word 0x82F83E34, XMemFree sub_82516910, GetCurrentThreadId sub_82B13200.
- N&B/Katamari address hooks outside the GPU (widescreen, photo capture, hooks.cpp, me hooks, WMV decoder) are not
  built (gated / not in CMake) - checked.
- RENUT=OFF PC build does not link in this base (renderer symbols); build with RENUT=ON only.
- Missing from the base archive, copied from the R6V tree: XenosRecomp dxc-bin, out/glslang validator,
  out/deko3d_tools (spirv-cross, uam). tools/build_switch.bat = R6V's (PYDIR = Python313).
- Shaders: 594 containers in the executable (59 VS, 535 PS) -> out/renut_shader_dump. Packs (XEPACK, "NCH" header)
  are compressed; runtime dumps may add more.
- Boot 1 (PC): reached audio init, died on unregistered 0x829FE470 (callback). 187 gap entries from
  pointer_scan/code_pointer_scan added to app/config/renut_funcs.toml.
- Switch: the R6V uam.exe has no dk_h2op; uam does not build here (no MinGW; MSVC-target attempt in
  tools/build_uam.bat + tools/uam_win_shim stops on near/signbit/enum conflicts). The two hand-written FSR GLSL
  (fsr_easu_ps / fsr_flat_ps .deko3d.glsl) are parked in tools/parked_deko3d_glsl: those two use the HLSL chain.
- Boot 3 (PC): in-engine intro renders, reaches PRESS START, no crash (after LockResource/LockSurface/Lock2DSurface
  bound to the base's *_unused_hook forms - XDK 6995 keeps the unused 2nd argument - and two bad sigmatch hooks
  unhooked: 82A94868 "SetTexture_Inline" (a getter) and 82B16300 "LineTexture_LockRect" (an import wrapper)).

### 2026-12-16 (later) — 0.1.1
- HW 0.1.0: main menu black with sound, menu reacts to buttons (menu/world shaders live in XEPACK packs; 238 captured on PC, cache now 832).
- PC crash in the menu after the shader fix: render thread read 16-bit indices at float-like addresses (ReadIndices16WithRange).
  The game rebuilds index-buffer headers (UI headers in physical scratch 0xE78005xx, heap ones too) before the render
  thread reads them. Fix in hooks/draw.cpp D3DDevice_DrawIndexedVertices_hook: indices copied at draw time like Draw*UP
  (call.up_indices, start_index 0), header validated (type 2, address not 0x2xxxxxxx-0x7xxxxxxx; bad ones logged + skipped).
- PC run menu6 (240 s scripted): no crash, menu sky background renders, 0 new shaders. Still missing: menu text and most
  world geometry (gameplay = fog colour + HUD + a few outlines). Next: why colour draws vanish (109k depth-only draws/10 s).
- 0.1.1 NRO: out/release/smwos-nx-0.1.1.nro md5 c58492e6309977e025705ebf28328dc2 (copied to SD over DBI MTP, read-back md5 verified).

## Switch 0.1.3 transition test
- out/hw_logs/transition/renut_003.log from MTP shows 600 game frames, 12000 draws and 600 drawn colour resolves per 10 seconds after the movie. A running render thread does not prove that scanout updates.
- webshadows_switch_defaults.toml selects copyTextureRegion over DrawResolveCopy, disables barrier merging and lean barriers, resolve skipping and row handover. Capture full device state and bound surface headers with chain reuse off. Check performance on hardware.
- PC transitionB reached Press Start. The PC backend cannot test deko3d. Check both B during the movie and natural completion on Switch. Verify the draw-resolve counter stays at zero. No changes to the installed NRO or saves.

## 0.1.6 menu
- 0.1.5 hardware screenshot 20261217163657 and renut_006.log under out/hw_logs/v015. Text was present. No UI artwork/icons. Handheld claimed player 1 and Pro Controller was a guest. Use input_single_player on Switch.
- PC out/pc_runs/uilayout showed that VS 3ED5EFA76DF1FB62 got stale c0-3 and zero c5-11. out/pc_runs/ring016 shows inline PM4 C0302D00 00000000 + 48 VS words followed by 00054800 and texture fetch 0, pad, 00025000 and 3 words. Ring points at last word. The 62-word suffix supplies the missing transform, modulation and texture.
- device.cpp WebShadowsMenuPacket and draw.cpp apply this for the matching indexed strips on the title targets during QueueDraw only. Full snapshots required (snapshot deltas off). Do not persist arbitrary packet words to the device. An earlier broad test (pm4016) got incorrect resolve aliasing and a render-thread access violation during the 3D scene. Final scope016 passed the transition through 48 seconds with the existing missing world geometry.
- PC automation uses --input_script=8:A,12:START,21:DOWN,26:DOWN (seconds after first input poll). Keyboard posts alone do not suffice without mnk_mode.

## 0.1.7 gameplay geometry
- User confirmed the 0.1.6 menu. Switch log out/hw_logs/v016/renut_007.log reached gameplay shader compilation. Re-enable asynchronous shader variants for 0.1.7.
- PM4 capture from PC indexed and non-indexed draws showed SET_CONSTANT 0x2D with VS and PS word addresses, inline type-0 texture fetches and render state. Consume packet lengths from the last cursor to the ring end and reset on RewindRing. The earlier 0.1.6 menu path still owns its matching packets.
- geom17a (float constants) restored silhouettes. geom17b (fetch constants without stale guest header pointers) restored materials. geom17c also applies depth, blending, alpha, mask and cull state. Full device snapshots, single player, scripted PC run from menu to street, 101 seconds. See out/pc_runs/geom17c/captura_019_0097s.png. Switch rendering and performance unconfirmed.

## 0.1.8 (smwos-018.nro) — missing gameplay shaders
- HW 017 (= 0.1.7, md5 92ce4d1c...): user reports basic gameplay, 3D incomplete. Log out/hw_logs/v017/renut_008.log:
  gameplay 15-20 fps (render thread 30-60 ms a frame), DRAWS NOT DRAWN all "no host shader" (up to 24533 per 10 s),
  26 shaders captured to the SD's shader_capture (55 files there, 26 new).
- Added with renut_shader_dump.py --dumps out/hw_logs/v017/shader_capture (858 shaders), switch_shaders.ps1, rebuilt.
- On SD as /switch/smwos-nx/smwos-018.nro (md5 5b80ffca0e6d4da0cac971381ab4b4c6, read back over MTP). HW untested.
- Also seen: 16 "vertex stream not committed in guest memory" (zeros drawn), read cache off (out of memory).
- Next: each HW run, pull logs/ + shader_capture/ and re-add new shaders until "no host shader" is 0; then speed.

## 0.1.9 (smwos-019.nro) — 018's shaders were never in the Switch table
- HW 018: graphical inconsistencies, radar (left) black, blocking web missing. renut_009.log (out/hw_logs/v018):
  GLSL package 858 but 22 of the 26 shaders added for 018 still "not in the shader cache".
- Cause: tools/switch_shaders.ps1 step 3 builds shader_cache_switch.cpp from the PC build's cache (--pc app/out/pc);
  I skipped the PC rebuild after renut_shader_dump. ORDER: renut_shader_dump --dumps ... -> build_pc.bat ->
  switch_shaders.ps1 -> build_switch.bat. Check: grep the hash in app/out/renut_switch/shader_cache_switch.cpp.
- 0.1.9: +1 new VS capture (859), table now 859 entries. On SD as smwos-019.nro md5 17d4761bd96a3c91377d6602d12ecb48
  (read back). HW untested: does the radar/web show?

## 0.1.10 (smwos-020.nro) — fps pass 1 + rumble
- HW 019 (renut_010.log, out/hw_logs/v019): gameplay 13-27 fps, ~1500-2000 draws a frame, render thread 25-60 ms,
  GPU 20-30 ms; "draw sources: ... a whole device copy each, 3988 MB" per 10 s: banjo_renut_snapshot_deltas was off
  (0.1.6/0.1.7 needed it off because WebShadowsConstants / the menu override write the device with memcpy, unmarked).
- Fix: device.cpp WebShadowsConstants and draw.cpp menu override TouchRange every field they write; deltas back on in
  webshadows_switch_defaults.toml. PC fps1 (deltas on) vs fps0 (off), same input script, 105 s: identical screenshot
  pattern (the game's swing blur at 96 s and a black top band at 105 s appear in both: pre-existing); 576 bytes kept a
  draw instead of 12712. Fast draws still 0 % (next to look at: why, banjo_renut_fast_draw).
- Rumble: sdk/src/input/input_system.cpp SetState: with input_single_player and more than one real pad, only the pad
  that gave input last (active_devices_) rumbles; the others get zero.
- +2 shaders from the 019 run (861). NRO out/release/smwos-nx-0.1.10.nro md5 78524814fc6c5c240f57d8fd9a58c130,
  copied to the SD as /switch/smwos-nx/smwos-020.nro (read-back md5 verified).

## 0.1.11 (smwos-021.nro) — fps pass 2: fast draw path back
- HW 020 (renut_011.log, out/hw_logs/v020): deltas on (~500 bytes a draw) but no fps change: gameplay median 17.6 fps
  (019: 17.7), render thread ~42 ms (still the limit), GPU ~30 ms, ~1750 draws a frame. Fast draws 0 %: the fast path
  needs banjo_renut_chain_reuse (draw.cpp cfg_slow: fast_draw && persistent_shared && fetch_data_unread && chain_reuse).
- 021: chain_reuse, banjo_deko3d_texture_skip, eot_deko3d_bindless_tracked back to true (0.1.3/0.1.4 had set them off
  while chasing the black menu, whose cause was the ring packets). PC fps2 with these on: frames look as the controls
  (the yellow-lit suit at 40 s is in fps0/fps1 too); PC reports 0 % fast anyway (the PC path may not use it).
- If the menu or movie transition breaks on HW: add banjo_renut_chain_reuse = false (then texture_skip, bindless) to
  the SD's webshadows.toml, no rebuild.
- +12 shaders from the 020 run (873). NRO out/release/smwos-nx-0.1.11.nro md5 5e82c8f5056c9b6455b25affa29ce758,
  on the SD as /switch/smwos-nx/smwos-021.nro (read-back md5 verified).

## 0.1.12 (smwos-022.nro) — fps pass 3: base speed settings restored
- HW 021 (renut_012.log, out/hw_logs/v021): gameplay median 18.9 fps (020: 17.6), render ~41.5 ms, GPU ~28 ms,
  fast draws still 0 %: every miss "no state" — StoreFastStateLocked only keeps state when constants are pushed
  (banjo_deko3d_push_constants), which was false.
- Diff vs renut-ultimate-base/app/katamari_switch_defaults.toml: the 0.1.3 transition test had turned 16 base speed
  features off (push_constants, uam_gvn/prmt/uniform_branches/wide_rows, early_hoist, early_z, vs_outputs,
  txq_constants, alpha_spec, barrier_merge/lean, ring_cleaner, draw_resolves, resolve_skip, store_cards). All 16 back
  to true in 022. Kept: color/scanout handover off, capture_raw, all_surface_headers, chain_reuse/texture_skip/bindless
  on (021), snapshot deltas, single player, logs. The 021 defaults are saved as out/webshadows_switch_defaults.021.toml.
- If 022 breaks something: set the suspect keys back to false in the SD's webshadows.toml (no rebuild).
- NRO out/release/smwos-nx-0.1.12.nro md5 f9bfae7bc41af33c9599d627efa32e17, on SD as /switch/smwos-nx/smwos-022.nro
  (read back). HW untested.
- HW 022 (renut_013.log, out/hw_logs/v022): fast draws 100 % (push_constants was the gate); render thread 41.5 -> ~26 ms,
  but GPU 28 -> ~46-48 ms (stays there after compiles settle), so gameplay median 17.9 fps. New uam options = new DKSH
  cache file (deko3d_shaders.bin, was deko3d_shaders_f158.bin with 600 variants): 204 blocking run-time compiles, a
  33 s freeze at load. One-off: the cache keeps them on the SD.
- Test 022b (no rebuild): SD webshadows.toml adds draw_resolves / barrier_merge / barrier_lean = false (as in 021,
  GPU 28 ms). Original toml in out/hw_logs/v022/sdtoml, test one in sdtoml_new. msaa_level = 4 is the player's
  option and a big GPU lever if still GPU-bound.
- HW 022b (renut_014.log, out/hw_logs/v022b): settings applied (0 drawn resolves); GPU 46 -> 33.5 ms, render 24 ms, but
  median 14.9 fps: the game thread itself was short of CPU. rex_profile: the "uam compile" thread on core 2 used 75-88 %
  through all gameplay (334 run-time variants in 4.5 min, the 10 % background share not holding: variants a draw asks for
  are not rested), above/beside the game threads on a 3-core process. One window where it stopped: 17.5 -> 24.5 fps.
  One scene ran 56 fps (render 13.6, GPU 17.6).
- Test 022c (no rebuild): SD toml also sets alpha_spec / vs_outputs / early_z / txq_constants = false (the per-draw
  shader specialisations; 021 had them off and compiled 48 a run). Toml in out/hw_logs/v022c, on the SD 12-17 (md5 397b5664, read back).
- HW 022c (renut_015.log, out/hw_logs/v022c/run): worse, 13.3 fps median, render 38 ms, GPU 43 ms; 338 compiles (84
  blocking), the uam thread 77-99 % of core 2. Cause: the spec settings are part of the variants' keys, so every toml
  change made the 576-variant SD cache miss and the console compiled again. Stop flipping settings on the console.
- Fix: the cache compiled on the PC. tools/deko3d_variant_cache.py --list out/sd_cache/pipeline_list.bin --merge
  out/sd_cache/deko3d_shaders.bin --runtime-log out/sd_cache/deko3d.log --out out/sd_cache/new/deko3d_shaders.bin:
  8079 pipelines, 3799 variants (SD had 501 of the 3386 the list needs), 41.7 MB, 0 failed (uam defaults = flags 1471 =
  deko3d_shaders.bin, the file the console reads with base uam options). To push with it: the 022b toml
  (out/sd_cache/push/webshadows.toml), and delete deko3d_shaders.bin.idx on the SD so the console indexes the new file.
  Pushed 12-17 as test 022d: cache md5 dc3be102 + 022b toml md5 1287ad25 (read back), old .idx deleted. HW untested.
- HW 022d (renut_016.log, out/hw_logs/v022d): the PC cache works: 3799 variants read (580 ms, index rebuilt), 107
  compiles (4 blocking) in the whole run, the uam thread 0-10 % of core 2. Median 16.2 fps, render 31 ms, GPU 33.5 ms.
  BUT this run's clocks were CPU 1020 / GPU 460.8 / memory 1331 MHz (stock handheld, what banjo_gpu_boost asks), the
  runs before at 1428 / 614.4 / 1600 (the user's overclock). Scaled to those clocks it is about render 22 ms and GPU
  25 ms. Compare runs only at equal clocks (rex_profile "clocks:" line). At 1020 MHz the CPU total was 260 % of 300 %:
  JQ worker 1 59 %, render 54 %, Game Master 31 %, an XT thread 27 %.
- Target: stock clocks (the user, 12-17: OC off). Test 022e: SD toml = 022d's + msaa_level = 2 (was 4; the only MSAA
  key set, so both modes). md5 c2b4c56e, read back. HW untested.
- HW 022e (renut_017.log, out/hw_logs/v022e/run; stock clocks): msaa 2 took GPU 33.5 -> 29.8 ms, fps unchanged
  (15.8 median, 022d 16.2), render 30.8 ms, CPU total ~255 % of 300 %. At stock clocks the guest CPU is the limit,
  not the GPU. Next: LTO build (app/out/switch-lto, CMAKE_EXTRA=-DBANJO_SWITCH_LTO=ON) as smwos-023; then PGO if it helps.
- 023 (0.1.13): the 022 sources and defaults, LTO (app/out/switch-lto, BANJO_SWITCH_LTO=ON; ~35 min from scratch).
  out/release/smwos-nx-0.1.13-lto.nro md5 ca1d7e14f30da3012ecd7cd9f498210b, staged out/release/sd23/smwos-023.nro;
  on the SD 12-17 as /switch/smwos-nx/smwos-023.nro (read back), HW untested. Compare with 022e at stock clocks (same SD toml, msaa 2).
- HW 023 LTO (renut_018.log, out/hw_logs/v023; stock clocks, msaa 2, PC cache): median 17.4 fps (022e 15.8, +10 %),
  render 27.9 ms (30.8), GPU 27.2 ms, CPU total 232 % (255 %); 6 compiles, 0 blocking. LTO kept. Next lever: PGO
  (-DBANJO_PGO=generate build, a HW profile run, then -DBANJO_PGO=use with LTO; docs/building.md, tools/pgo_*.py).
- 024 PGO step 1: instrumented build app/out/switch-pgogen (-DBANJO_PGO=generate -DBANJO_SWITCH_LTO=ON, make from
  C:\devkitPro\msys2\usr\bin at the END of PATH; 44 min). Staged out/release/sd24/smwos-024-pgogen.nro md5 0676c636.
  It writes /switch/smwos-nx/pgo/banjo_pgo_<N>.stream every 2 min, at HOME and exit. Then: pgo-inplace/ holds the
  base's .gcda (another game): move them aside, python tools/pgo_merge.py <streams> pgo-inplace, then build
  -DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON in app/out/switch-pgo (same source path). On SD 12-17 (read back); no pgo/ folder there yet.
- PGO step 2 (12-18): profiling run 8.5 min (renut_019.log in out/pgo_streams, stock clocks, gameplay 10-16 fps
  instrumented), one stream banjo_pgo_1.stream 8.4 MB. The base's 567 .gcda moved to out/pgo-inplace.base; merged
  into pgo-inplace/ (607 files). Step 3: app/out/switch-pgo (-DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON) = smwos-025.
- 025 (0.1.14): PGO + LTO, app/out/switch-pgo (30 min); tools/pgo_profile_check.py: 0 functions lost.
  out/release/smwos-nx-0.1.14-pgo.nro md5 17b48a4bb7802ef260eb9526294054c4, on SD as smwos-025.nro (read back).
  HW untested; compare with 023 (17.4 fps) at stock clocks. Retrain after edits to the draw path.

## 0.1.15 (smwos-026.nro) — missing prompts / mission objectives (user, 12-18: PGO 025 still slow, base on 023)
- 025 PGO judged still slow by the user: kept 023 (LTO) as the base. PGO folder app/out/switch-pgo kept.
- Cause found: WebShadowsConstants (the game's inline ring packets: VS constants, fetch 0, render state) ran only
  before DrawVertices / DrawIndexedVertices. DrawVerticesUP, DrawIndexedVerticesUP and BeginVertices (UI text paths)
  drew with the packets still unconsumed, so the next draw got them. A PC diagnostic (removed) counted packets
  arriving before UP draws (13,524 words) and Begin draws (672) in a 105 s run. Now all five hooks call it.
- PC scripted run reaches only cutscenes (no HUD on screen), so not visually confirmed there. Old draw.cpp in
  out/draw.cpp.023. If prompts stay missing on HW: try banjo_renut_snapshot_deltas = false in the SD toml (the 0.1.6
  menu fix was made with full snapshots), then a Switch screenshot of where text should be.
- LTO build app/out/switch-lto: out/release/smwos-nx-0.1.15-lto.nro md5 4aa0bb8de38bcc296a54ad52acfe775e, on SD as
  smwos-026.nro (read back). HW untested.
- HW 026 (user, 12-18): still nothing of the HUD: no prelude text, no objective ("eliminate symbiotes") by the map, no
  health/icon at the right, no button prompts. The PC build shows no HUD either (reproducible there).
- PC findings (hud3-hud6 runs, out/pc_runs): banjo_renut_diag_draw_log_s=80 logs two gameplay frames: both end with
  the post-process chain (B3A00844 VS, mip chain 512x256 .. 64x32, final 1280x720 fmt 20 into 82F70CF8, resolve to
  82F70E5C) and NO draw after it: the HUD is never submitted. Ring PM4 tallies (temp diagnostics, removed): consumed
  segments 2B/2D/3B/46/60 + type 0; segments dropped unread at rewinds 2B/3B/3C/54/60 + type 0: no DRAW_INDX(_2), no
  INDIRECT_BUFFER. So no draw is lost in the ring; the game's HUD code does not draw at all.
- Unhooked in this game: DrawIndexedVerticesUP, BeginIndexedVertices, Begin/End/RunCommandBuffer (Katamari addresses).
  sub_82ABD4A8 / sub_82ABD798 (9-argument, beside BeginVertices) write floats straight into the ring: not them.
- XeCryptMd5* are stubs (called at load). A real MD5 (tried, reverted: out/xboxkrnl_crypt.cpp.orig is the stub file)
  froze the PC run at the title (save from the stub era failing its check?). Not the HUD cause as far as seen.
- Next leads: find the game's HUD render function (from a known HUD string / the radar draw on HW, which does draw)
  and why it returns early (a failed resource creation, a query, a flag from an unhooked or stubbed call).

## 0.1.16 (smwos-027.nro) — gameplay HUD
- Correction to 026 investigation. The 80 s sample was in a cutscene. sub_8260E570 skips gameplay widgets while *(u8*)(game + 0x48) is set. In hud027c frame 3898 draws 1279-1290 follow the full-screen composite and precede the radar.
- gpu/render/draw.cpp extends title depth bypass to gameplay UI strips/glyphs on the same targets with depth 762. Alone this left empty health outlines after the opening.
- gpu/d3d/hooks/device.cpp keeps inline 00022200 state before the 62-word UI suffix when current depth is 762/766 and incoming depth is 762. In particular the health mask/fill alternates 07060400 and 07060706. Replaying the entire prefix broke the menu (hud027e).
- PC hud027g captures 036 and 044 show Prelude, objective, health portrait and navigation hint. Radar still malformed and occasional dark scene frames. Specific combat/swing icons and hardware unverified.
- LTO release SHA256 e3edefc34128b07c91fbb090947f4238354d2d83d69fad4b4e8fd6223d4da128, read back over MTP. 026 retained.

## 0.1.17 (smwos-028.nro) — intermittent portrait on Switch
- 027 hardware evidence in out/hw_logs/hud028, renut_023.log and five captures. Four show only the portrait outline. All have black radar. RT appears stacked in a trigger icon, left unchanged.
- gpu/d3d/hooks/draw.cpp clears and restores stale slot 0 header during gameplay atlas overrides. gpu/render/draw.cpp includes mask and additive strip blends 07060400/07060106 in the depth bypass.
- PC hud028a captures 035-051 retained the portrait over 50 s. Radar and intermittent dark scene frames unresolved. PC also showed a stable portrait in late 027 captures so verify on hardware.
- LTO SHA256 43a731eafa263ac1a8706a1b61219ae15c8ef65a1fce3c3b0ef96d3770772726 verified via MTP read-back. 027 retained.

## 0.1.19 (smwos-030.nro) — missing shaders + ZL/ZR prompt (other session's work, built 12-17 20:28)
- 48 shaders captured on the Switch but missing from the build (44 + 4 found with target lock) added: Switch package
  (app/out/renut_switch, 20:07) holds all 921 shaders of out/renut_shader_dump (checked by id, 0 missing).
- ZL/ZR trigger sheet change (textures.cpp) and input_system.cpp edits included. Incremental LTO rebuild was a no-op.
- out/release/smwos-nx-0.1.19-lto.nro md5 97165ce95e89bb7143d9c5689d0ad618, on SD as smwos-030.nro (read back). HW untested.

## 0.1.20 (smwos-031.nro) — HUD back (030 regression)
- HW 030 (user): no button prompts, no mission text. PC (models030h, 720p) drew the full HUD, so Switch-only: 030 set
  banjo_renut_render_height_handheld 648 / docked 810. Below/above 720 the HUD is redrawn over the upscaled copy
  (render/ui_scale.cpp), where the HUD depth bypass (render/draw.cpp, targets 82F70CF8/82F70D80) does not match.
  031: both back to 720 (docked 1080 would hit the same path). 030 toml kept in out/webshadows_switch_defaults.030.toml.
  To lower resolution later, the bypass must also cover the ui_scale targets.
- SD webshadows.toml sets no render height (checked). Note: tools\build_switch.bat run from PowerShell with *> wrote
  nothing and did not build; run it from bash (cmd //c) instead.
- out/release/smwos-nx-0.1.20-lto.nro md5 ae230c0d268ab3ca6477d55ee65f6f98, on SD as smwos-031.nro (read back). HW untested.

## 0.1.21 (smwos-032.nro) — black radar, flickering portrait / mission strip / prompts
- Radar: D3DDevice_Clear (82ABE740) and ClearF (82ABE618) exist in this game, inlined differently from Katamari's, and were
  unhooked: no game clear reached the renderer, so the radar's 3D map failed GEQUAL against the scene's depth. Hooked in
  gpu/d3d/hooks/draw.cpp; the 8 direct `__imp__` calls in generated/renut_recomp.{22,63,98,131,132,143}.cpp go through the
  hooks (redo after a codegen: tools/hook_bypass_check.py must report only sub_82AB9A08, which predates this).
- BeginTiling's whole clear uses the tiling extent, not the tile's cut viewport (rows 256-719 were left uncleared).
- Portrait / strip / prompts: RewindRing threw away unread packets, sometimes including the 62-word HUD state packet.
  It now consumes what is pending and carries a trailing HUD packet to the ring's start (hooks/device.cpp).
- render/draw.cpp: the HUD depth bypass is part of the render-state id (the Switch fast path could reuse the scene's
  depth state for the HUD); depth-only clears are bounded by the depth target (shadow map rows 720-1023 never cleared).
- Black scene flashes on PC only: PC runs lacked the Switch's banjo_renut_all_surface_headers (the game re-points its
  surface headers between EDRAM views). Pass --banjo_renut_all_surface_headers=true --banjo_deko3d_scanout_handover=false
  to PC runs. Paused prompt, bad captures: 4/37 and 10/37 without, 0/36 with (chain reuse off), 0/28 with it on (as
  shipped). Look at the captures: a run whose START press was missed sits on the title and scores 0 bad.
- input_script takes LS and RS. The NRO's version string follows the release number from here on.
- Known: alpha-tested shadow casters still stop at row 720 of the shadow map; LS/RB glyphs keep the Xbox lettering.
- Emulator: the patched Ryujinx (F:\Ryujinx\src\build) runs the NRO's deko3d path with renut_prefetch_selftest = false in
  webshadows.toml (without it 031 and 032 both stop at the title, in RexSpecLoadSelfTest) and nfsmw_captura_* for captures.
  Same save, same prompt: 031 shows no prompt text and the whole street in shadow; 032 shows both right, and in play the
  radar, portrait, strip and prompts in every capture.
- The LTO link needs about 6 GB for temp files and page file on C:; set TMP and TEMP to another drive.
- out/release/smwos-nx-0.1.21-lto.nro md5 c65bc0c8672fdf2ba18ae53a649e466d (stage032/smwos-032.nro), on SD as smwos-032.nro (read back). HW untested.

## 0.1.22 (smwos-033.nro) - fps: the pulse that slept (12-23)
- HW 032 (renut_030.log, rex_profile.log; stock 1020/460.8, msaa 2): median 16.6 fps, a frame 60 ms: Game Master 20 ms CPU
  + 22 ms asleep in short sleeps, JQ worker 1 36.5 ms CPU, renut render 29.5 ms CPU, GPU 22-42 ms.
- Cause: the job dispatcher (sub_82962D70, sub_82962BB8/BC8 -> sub_82B16C88 = NtPulseEvent) pulses ~216 times a frame; our
  Pulse was Set, MaybeYield, Sleep(10 us), Reset = ~0.09 ms asleep each on Horizon, ~19 ms a frame. Game Master's 3306 yields/s
  match the 3176 pulses/s. Fixed time: 1428 MHz (v020/v021 logs) gave 18-19 fps, 1020 MHz 16-17. It also hid what PGO (025) gave.
- Fix: thread_event_pulse_exact = true (port 404; kanelynch-nx has it on). JQ workers' short sleeps are idle polling (left).
- Also: banjo_renut_dynamic_resolution_handheld (540-720, budget 31.5 ms, HUD stays full size); PGO + LTO again with 024's
  training stream (functions changed since, e.g. the draw hooks, have no profile: retrain when the draw path settles).
- PGO builds: the profile fits only sources at the G: path. Build with BUILD_DIR on F: (F:\smwos-work\build_pgo.sh ->
  F:\smwos-work\switch-pgo); G: is only read. The Switch build runs no codegen.
- Emulator (032 + the key): loads, plays, HUD complete; dynamic resolution forced through 540-684 lines: HUD, minimap, shadows right.
- Next limits at 33.3 ms: JQ1 36 ms (draw burst; ~2000 draws, 790 of them quad lists of two shaders, C447A6 and 07FE36,
  candidates for merging), render 30 ms, all threads ~2.5 cores. A fourth core needs a Sphaira forwarder made for this NRO
  (the 032 run was under 053F84187091A000, not one of this NRO's ids).
- 033 = PGO + LTO (F:\smwos-work\switch-pgo), md5 88560a5c9298fe33e099405a78c9d9db; out/release/smwos-nx-0.1.22-pgo.nro and
  stage033/. On the SD 12-23 (read back) with frame_cap = "30" in webshadows.toml (it applies to 032 too). HW untested.
- Emulator: the shared Ryujinx dies at start with 033 and a long input_script (KThread.GetThreadName follows a garbage pointer,
  homebrew has no nn::os ThreadType; stack overflow). F:\smwos-work\ryu\go_emu.sh runs a private copy without that lookup:
  033 loads and plays the ambulance mission for the 180 s run.

## 0.1.22 on the console (2026-12-23, stock clocks 1020/460.8/1331, handheld)
- renut_031 + rex_profile: 21.8 fps in gameplay against 16.9 (0.1.21); by draws a frame 25.8/23.9/21.4/16.1 against 19.2/18.1/14.6/14.0.
- Big fight (reports 57-68, ~13.5 fps), ms a frame, against normal play (~24 fps): GM 45 (22) + naps 21 (18), XT@82A32418
  audio 33 (9), JQ1 36 (29), render 28 (23). CPU-bound; GPU ~30.
- GM's naps: sub_82962D70 waits for jobs by polling Sleep(0) (sub_82B13248); XThread::Delay / MaybeYield make it a 100 us sleep
  (~0.36 ms on the console). Test A: switch_yield_backoff_exempt = "Game Master" (emulator: 0 naps, plays). Not measured on hardware.
- Test B: switch_profile_stacks (2 ms); tools/profile_by_thread.py with F:/smwos-work/switch-pgo/renut resolves the names.
- Four 1.2-3 s freezes: run-time shader variants a draw waited for (now in the card's DKSH cache).

## 0.1.23 (smwos-034) - fps in big fights (12-23)
- Test A on the console (switch_yield_backoff_exempt = "Game Master", hw033A): naps gone, no gain (25.8/23.9/21.4/16.1 -> 24.5/20.3/19.6/16.3
  fps by draws a frame, other scenes): the nap time became yields. Dropped.
- Test B (switch_profile_stacks, hw033B/full; analysis F:\smwos-work\fight.py): fights 14.4 fps against 26.6 in light play. ms a frame:
  GM 43 (21), XT@82A32418 audio 32 (7), JQ1 31 (24), render 25 (18), JQ0/2/3/4 8-10 each (4-6), XMA 5 (1.5). GM is flat (top function 1.2 ms).
- Render: 12 ms of it PrepareGeometry. The 12-16 stale-header fix copies EVERY indexed draw's indices (call.up_indices), which no cache
  took: ~1,600 draws a frame read + ranged (strip markers: two scalar loops) + rebased + uploaded. Now smwos_up_index_cache: the copy is
  hashed, lists seen in an earlier frame draw from a kept copy (24 MB, log line "[smwos] immediate indices kept by content").
  Still off for the same reason: whole buffers, mesh objects ("kind" in the whole-buffer line). Bigger step: capture the header's words.
- Audio: 15 ms in sub_82A68778 (biquad), sub_82A63050 (mix), sub_82A6C428 (resampler): native loops, app/src/cpu/smwos_audio_native.h,
  put into the generated functions by tools/smwos_audio_inserts.py (rerun after a codegen). Bit-exact against scalar references on the
  emulator's CPU (F:\smwos-work\nativetest: 12,000 cases, 0 bad).
- MTP: Windows keeps the old file list and SIZES across a session; a grown file is copied truncated. Replug before reading new logs.
- 034 = PGO + LTO, md5 5e272707bd79abd548f8ff9ac8668b6e, out/release/smwos-nx-0.1.23-pgo.nro, on the SD 12-23 (read back). Emulator, 185 s of the
  ambulance mission: no errors, picture as 033's; 438,809 draws from kept lists, 2,267 read; render thread ~120 -> ~67 ms a frame
  (emulator CPU, not the console's). HW untested. Symbols: F:\smwos-work\stage034\renut_034.elf.

## 0.1.24 (smwos-035) - explosions, cheats (12-23)
- 034 on the console (hw034): 23.5 fps in gameplay (22.0 with 033); 2200-3100 draws a frame 19.5 (16.8); render thread 14.6 ms (23.4). Fights 13-17.
- Explosions: single GPU frames of 88-107 ms (20:27:42), one step down (720 to 684) seconds later. Now smwos_dynamic_spike_ms (surfaces.cpp):
  two GPU frames in a row over 42 ms and over the CPU side's time take the low height (540) at once, held 2 s after the last one. Heights
  540/648/720 only (banjo_renut_dynamic_steps 1: both settable codes keep theirs, so no targets are made again), down_s 1.5, weight 0.12.
- Cheats: app/src/smwos_cheats.cpp, rows in the game menu, keys cheat_* in webshadows.toml, all off. tools/smwos_cheats_inserts.py puts
  the calls into four generated functions (rerun after a codegen). cheats_log = true logs hits and state. Hits are in sub_82591BF0 (inline
  setter), not in sub_8256E1D0. PC: x5 took a 45-damage hit to 225; health written to 5 was 400 again; 102 upgrades lent; 25 % speed.
  Not seen on the PC: an experience award; Spider-Man being hit with "no damage" on.
- Intro slow motion: the game asks for none. Global factors 1.0 throughout, no character has its own speed, scene and narration run 1:1.
  At 25 % game speed the picture slows and the narration does not. Spider-Man's run and dive after it is the scene's second part, no input.
- Addresses: game object 82F51288 (+212 timer, +288 player); entity +12 transform (+48 position), +28 components; upgrades 82F4F4CC.
- 035 = PGO + LTO, md5 1b721a252174c3e2926c1b3c23187e6e, out/release/smwos-nx-0.1.24-pgo.nro, F:\smwos-work\stage035 (with symbols). Emulator:
  ambulance mission with cheats on, no errors; 540/648/720 walked by banjo_renut_dynamic_test_s = 8, picture clean, no targets made again;
  the menu's cheat rows change and are saved. F:\smwos-work\spiketest runs the real controller on a made-up 3 s explosion (100 ms GPU
  frames): ~11 to ~15 fps, 720 again ~4 s after it. HW untested. The menu does not draw on the PC build here; use the emulator (emenu.py).

## 0.1.25 (smwos-036) - big fights: where the main thread's time goes (12-25)
- 035 on the console (F:\smwos-work\run035, renut_037.log): 23.0 fps, slowest quarter 15.6; explosions: GPU frames over 50 ms ~4.4 -> ~1.6 a
  minute, longest 107 -> 81 ms. Big fight 12-18 fps for ~3 min; per frame there: GM 51 ms CPU + ~14 ms asleep + ~7 ms pushed off its core.
- Intro against a 360 video (youtube hjrB_Pgccco): same events at the same times (within ~0.5 s in 30 s), the run and dive and the yellow
  patches on the suit are the original's. Closed.
- sub_828A8828 is a flat list of ~80 subsystem calls, once a frame: no physics catch-up steps. tools/smwos_phases_inserts.py (after the cheats'
  inserts, after a codegen) times each; log "[smwos phases]". PC, the user's save (F:\smwos-work\usersave, pcsave.sh): biggest 823BB510,
  828A83F8, and 826CD8B0, which is only a wait for jobs (sub_82962D70: polls and helps, Sleep(0) at each miss).
- Those Sleep(0) come from low priority guest threads: XThread::Delay always slept 100 us (0.2-0.4 ms real), never the yield backoff. Now
  switch_smart_nap (threading_posix.cpp, RexSmartNap): a yield at first, then a sleep that ends when a job group finishes (sub_82963600).
- smwos_main_thread_first: GM at 0x3A. smwos_ab_test_s = 6 (on in this build) walks the four settings; compare "mode N" lines at like load.
- PGO retraining with a fight is the next lever: the profile dates from 024, ~14 of GM's 43 ms are in code it never saw.
- 036 = PGO + LTO, md5 f5395e0bb56f9ed11536874e365be0aa, out/release/smwos-nx-0.1.25-pgo.nro, F:\smwos-work\stage036 (with symbols). Not run anywhere before the console (the user's choice). Compare: python F:/smwos-work/ab.py LOG
- 036 on the console (12-25, F:\smwos-work\run036, renut_038.log; ab2.py): setting 3 (both) wins in every busy band: against setting 0, -4.3 ms at
  52-58 ms a frame, -3.7 at 58-90; either one alone ~1-2 ms. Light play 33-34 ms (the 30 cap). Biggest fights 50-76 ms (13-20 fps).

## 0.1.26 (smwos-037) - both thread settings on, button prompts, cheats on - (12-26)
- switch_smart_nap and smwos_main_thread_first are on, smwos_ab_test_s off.
- Packs are 512 KB pieces, each "NCH" + LZO1X (F:\smwos-work\tex36\nch.c unpacks; x.py decodes tiled BC). All button prompts are in GAME.XEPACK
  only: X Y / A B 256x256 at 0x1a6e000 of the unpacked pack, sticks / D-pad next, LT | RT at 0x1a9a000, LB / RB after. Texts name actions
  (~jump, ~r1) and draw the same pictures.
- app/src/smwos_buttons.h: at upload the X Y / A B sheet's halves change places (not with input_xbox_layout = false; read when the sheet loads),
  LT | RT is redrawn as SwitchLauncher's pills, ZL red, ZR blue, over the original's whole extent (3..124 x 39..216).
- input_minus_hold_ms = 600: - held opens the game menu at the first cheat (F9 on the PC); a short press reaches the game on release.
- PC test driver: drive2b.py / pcsaveb.sh (the main menu's icon is a red B now).
- 037 = PGO + LTO, md5 a223e91fcfd96f51bdea79128c856850, out/release/smwos-nx-0.1.26-pgo.nro, F:\smwos-work\stage037 (with symbols); on the card (verified) 12-24.

## Sync with the ultimate base 5c5e409a (smwos-038.nro, test build, 2026-12-24)
- Everything in docs/ultimate-sync.md: new generated code (register diet, setjmp, 350 promoted call sites, 615 localized copies), all
  shaders packaged again, uam builds on this PC (WinLibs). LTO, no PGO: its speed says nothing about the sync until retrained.
- Fallback: 037 (0.1.26). Untested anywhere before the console, at the user's request.

## 0.1.27 (smwos-039) - training build, and why 038 was slow (12-25)
- 038's long session (F:\smwos-work\run038, renut_040.log, ~11 min) recorded no profile: 038 is LTO without BANJO_PGO=generate. The two streams
  on the card are 024's, trained at the G: path: never merge them again.
- 038 against 036 at the same clocks and toml (python F:/smwos-work/cmp38.py LABEL=LOG ...): GPU 33-43 ms instead of 22-30, render 17-34 instead
  of 10-19. The sync packaged every shader again, so the card's deko3d_shaders.bin (key = FNV of the GLSL) no longer matched: 333 uam compiles in
  the run against 7, 132 draws waited for one (69.9 s) with the boost mode on, uam 40-80 % of core 2. Likely the cause of the GPU regression
  (boost mode slows the GPU); confirm on the next console run.
- Cache for the sync: made on the PC from the CARD's pipeline_list.bin and deko3d.log (5,872 variants, 0 failed) + the card's own entries =
  9,805 variants, F:\smwos-work\sync\cache039\deko3d_shaders.bin, md5 cda648e1b676365e17547f445fd3194b, on the card (the .idx deleted, the console
  makes it again). The older out/sd_new one held only 102 of the 342 shaders 038 compiled. Any change to the packaged GLSL needs this again.
- 039 = LTO + BANJO_PGO=generate, md5 4c20fa1cf9bffce8d65910fccf9f367c, F:\smwos-work\sync\stage039 (with symbols). It is slower than a normal
  build by design. The stream is saved after 2 minutes, then every 2 minutes, on HOME and at exit.
- Emulator (F:\smwos-work\ryu, shots x039, x039h): menu seen; the user's save loads and the 3D scene draws (1,736 draws a frame, as 034's
  city run) by the log only - the captures stop at 60 (nfsmw_captura_max), on the loading screen; no errors, 1 new uam compile a run at most;
  streams written (6.8-8.4 MB); a trial merge gave 604 .gcda files (moved out again; 024's are in F:\smwos-work\sync\pgo-inplace-024). In the
  emulator press START at 65 s, not 40, or the title screen misses it.
- On the card over MTP (F:\smwos-work\mtp_put.ps1 FILE copies and reads back), md5 verified 12-25. HW untested.
- Next: the card's newest pgo/*.stream into a folder of its own, then F:\smwos-work\sync\use040.sh <that folder>. No source change in between.
- 039 on the console (12-25, F:\smwos-work\run039: renut_041.log 2 min 47 s, renut_042.log 20 min 42 s, stock clocks): no errors. The cache fixed
  038's GPU time: 23-31 ms at the same draws (038: 33-43, 036: 22-32); 43 uam compiles, 7 draws waited (5.7 s) against 333 / 132 / 69.9 s.
  fps with the instrumentation still on: 29.6 / 27.8 / 23.7 / 21.0 / 17.2 at 600 / 1200 / 1700 / 2200 / 2700+ draws (036: 27.6 / 28.1 / 21.0 / 17.1 /
  17.6); render 20-52 ms is the instrumentation's cost.

## 0.1.28 (smwos-040) - PGO + LTO on the synced base (12-25)
- Profile = 039's long session only (pgo_4.stream), merged into pgo-inplace. Build: F:\smwos-work\sync\switch-pgouse.
- md5 b44d8dcfa991d42844b5a79f31ea903c, F:\smwos-work\sync\stage040 (with symbols); on the card, md5 verified (12-25). 42 min build. The 4
  "mismatch" lines in the log are Vulkan enum notes (037 has them too), not the profile. tools/pgo_profile_check.py on two game code files,
  draw.cpp, queued.cpp and textures.cpp: 0 functions without a profile. The link's 123 "multiple global register variables" warnings (039: 2):
  tools/fixed_ctx_check.py finds nothing wrong (50,730 functions, 0 change x27, 0 host calls without RexGuestCall).
- Emulator (shots x040): the user's save into the rooftop fight, picture clean, no errors, 0 uam compiles.
- 040 on the console (12-26, F:\smwos-work\run040, renut_043.log, 17 min, handheld, msaa 2, frame_cap 30): the user is happy with it. No errors,
  3 uam compiles. 58 gameplay reports: median 29.9 fps (036 25.9, 039 24.8), slowest quarter 29.2 (18.1, 21.7), lowest report 23.6 (13.6, 15.8);
  86 % at 29 fps or more (16 %, 14 %), none under 20 (33 %, 14 %). By draws a frame (600 / 1200 / 1700 / 2200 / 2700+): 29.9 / 29.9 / 29.6 / 29.9 /
  29.5 fps, render 9-21 ms, GPU 22-30 ms. The log does not record the clocks; GPU time at equal draws matches 036's and 039's stock runs.
- Released as source on GitHub (Zumoly/smwos-nx, v0.1.28), no NRO: it holds the game's recompiled code.

## Webs that stay on Spider-Man (smwos-042, 12-30): not fixed there (the cause: the 12-31 section)
- Correction (12-30, after a run of 042 on the console): the webs still stay on him there, in pairs. The cause and the fix below are for one possible
  case only and do not explain the report; the real cause is not known. In unaltered PC sessions the mission's handles were all present (kill_web 2A,
  kill_webs 1C), so the fix never ran, and the 3 webs fired there were all removed within 3 s: the bug was not reproduced on the PC.
- The same console run also froze in the pod fight (no error in the log). Cause unknown; that 042's change plays a part is not ruled out.
- Report: run at a wall, press the button for the running start; the web shot at the wall stays on him, also in cutscenes, and they add up.
- Supposed cause (not the reported one), in the game's data: 828BFD08 removes one web by calling the script function kill_web(uint,num) through the handle at shooter+0x18. The packs
  leave out script functions their own scripts do not use: of the 94 packs with fire_web_adv only 8 have kill_web (MEGACITY is one, ACT1_PRELUDE
  is not). There the handle is -1, the call does nothing, the caller forgets the web's id, and nothing can remove it any more.
- What tools/smwos_webs_inserts.py does: with the handle at -1, 828BFD08 calls 828BFC58 (kill_webs(num), in all 94 packs) with the same time. It removes
  every web of the shooter, not only the one asked for. All six callers go through 828BFD08. Packs that have kill_web run as before.
- Checked on the PC build with the city's pack and the handle set to -1 by hand: the old build kept 6 of 6 webs (the oldest for minutes), the fixed one
  removed all that were followed to the end, 1.4-1.7 s after firing; with kill_web present 5 of 5 as before. The handle was forced; the missions played did not have it at -1.
- 042 = PGO + LTO, md5 66a543f1db0e9eaa3a315b585e502858, F:\smwos-work\sync\stage042; the version still reads 0.1.29. hook_bypass_check, fixed_ctx_check
  and pgo_profile_check clean. Emulator (110 s): boots, menu, starts loading the save, no errors. On the console: see the correction above.
- One PC run (the ~0.1.26 PC build) crashed at the menu on the render thread, in CopyElementWords (vertex_format.cpp), reading guest 0x39660520: not the webs.

## Webs that stay on Spider-Man (12-31): the cause, and the fix in 044
- To see it: on the ground, run at a wall and press L (LB). On the Switch it happens every time, on the PC never.
- 043 = 042's code plus a web monitor (app/src/smwos_webmon.cpp, tools/smwos_webmon_inserts.py). Its console log: the web is fired, the game calls
  kill_web for it 0.2 s later with a good handle, and it never leaves the shooter's list. On the PC the same calls remove it within 0.2 s.
- Reproduced in the emulator with 043, the user's save and an input_script (LSUP held, LB tapped, RSRIGHT now and then): 5 webs fired, 0 removed.
- Cause: the script kill_web compares ids with a uint ==, which leaves the integer 1 on the script stack; the branch after it loads that as a float and compares it
  with 0.0. Those bits are 1.4e-45, a denormal. The Xbox's scalar FPU keeps it; the Switch build runs all game code in the flush mode
  (BLUR_FPCR_ONE_MODE), where it reads as 0. So "ids equal" read as no, and the web was never found. The PC build switches modes, hence no bug there.
- Any script that branches on such a == was wrong on the Switch, not only the webs. Which others there are has not been looked at.
- Fix: tools/smwos_script_bool_inserts.py. The loads before the 16 float compares of the script interpreter (82977B08) go through SingleToDoublePure, which is exact
  in the flush mode. In both copies: renut_recomp.11.cpp and hot/n_82977B08.h (the localized one, which the Switch build runs; the first alone changes nothing).
  Run it again after a codegen AND after localize_native.py.
- tools/smwos_webs_inserts.py (packs without kill_web) stays, now without adding lines: the PGO profile goes by line.
- Windows can list an old state of the SD card over MTP: a new log shows only after the cable is plugged in again.
- 044 = PGO + LTO, the fix and the web monitor; md5 41bf523030662adbb1217fbf3f8f04ce, F:\smwos-work\sync\stage044.
  hook_bypass_check, fixed_ctx_check and pgo_profile_check clean. The same emulator route: 5 webs fired, 5 removed, each within 0.1 s of kill_web; no errors.
  On the console (12-31, the user): the webs go away. Fixed.
- Released as source, v0.1.30 (no NRO). The 044 NRO itself still reads 0.1.29: the number was raised after it was built.

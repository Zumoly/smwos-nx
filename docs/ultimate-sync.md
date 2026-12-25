# Sync with the ultimate base

- **Base commit: `5c5e409a9d31c5bc54c9ab34cb32f77b2c1c6a8d`** (taken 2026-12-24; before: `f4ee8fea`, the copy of 2026-12-16,
  ports 794-795). 20 commits, ports 796-987.
- One three-way merge a file (LAST -> NEWEST onto the port): 225 new files, 159 taken whole, 15 merged clean, 3 with
  conflicts. Left as they are, another game's lists: hot_functions.txt, katamari_switch_defaults.toml, banjo_hot_opt.inc,
  hand.txt, localized.txt, prefetch_ab.txt, prefetch_ahead.txt. THIRD_PARTY_NOTICES: the additions merged by hand.

## Conflicts
- `gpu/d3d/hooks/resource.cpp`: AddRef (82AB5270) / Release (82AB52E8) take the base's raw hooks; the other hooks keep this
  game's addresses.
- `sdk/src/input/switch/switch_input_driver.cpp`: both kept (this port's hold on minus, then port 934's second combination).
- `tools/switch_shaders.ps1`: the base's form with this PC's Python.

- `sdk/src/ui/switch_perf.cpp`: the base's clock reading lacks a closing bracket at `clkrstOpenSession` (does not compile); added here.

- Port 981 (relative .incbin paths) does not link with LTO: package the shaders with RENUT_INCBIN_RELATIVE=0.

## Prompt steps done
- Code generated again with the audited register diet (`non_volatile_as_local`, `elide_lr_stores`, `non_argument_as_local`;
  v64-v127 stay in ctx): `non_argument_audit.py` 456 entry + 19 return functions kept in ctx; with the option on, the only
  leftovers are setjmp's snapshots of unused values. `read_before_write.py`: nothing real. The tools take the folder as the
  FIRST argument (`--gen` reads nothing and reports 0).
- setjmp 82B2D190 / longjmp 82B2CD50 named (they ran as recompiled code before).
- Exit rule (`reg_liveness` EXIT_ABI) on: `cc_exit_census.py` 141 of 16,516 sites, all of them vrfip128 (writes its whole
  destination), the trap `twi 31`, funclet starts and unresolved branches; the same vrfip128 in the entry census.
- 350 indirect call sites promoted, 17 polymorphic sites without the cache, from a scripted PC fight: 84.4 % of 68.5 M calls.
- 615 localized copies (`localized_bulk.txt`) from the console profile of big fights (0.1.22).
- `app/src/smwos_inserted_functions.h` keeps the functions with our inserts out of the copies.
- uam builds on this PC with WinLibs' MinGW (8.3 path): the FSR shaders and the fp16 MAKO shader compile (dk_h2op).
- `RENUT_KATAMARI_SDK_NATIVES` OFF: those headers name Katamari's addresses.
- Library natives: 64 functions match exactly, but they are 0.46 % of the fight profile (memcpy 0.29 %, memset 0.14 %): not
  installed.

## Tests of the range (`tools/tests`)
- Python 60 of 70 at once; three of the rest pass their PC and Switch halves separately (WinLibs' path has a space), two pass
  with that work-around, uam_final_check needs the shaders. Not for this game: katamari_composite_hook, port_natives,
  peers_tew_918 (this PC's Python path). C++ 32 of 34 (one is test data, one needs LSFG's headers).

## Steps left
- Not run anywhere yet: the user asked to go straight to the Switch build (2026-12-24) and tests it. No PC verify run, no fight
  comparison, no emulator run, no second full post_codegen run to compare with this tree (it was resumed at steps 71 and 82).
- smwos-038.nro = LTO without a profile (md5 06fe6283298056cfccd5bfff6e88dd00, F:\smwos-work\stage038 with symbols);
  `fixed_ctx_check.py`: 49,978 functions, 0 findings. The old PGO profile does not fit this code: train again
  (`-DBANJO_PGO=generate -DBANJO_SWITCH_LTO=ON`, a console session with a big fight), then the `use` build.
- Shader variants for the card: out/sd_new/deko3d_shaders.bin (4,062, 0 failed); merge with the card's file first, delete its .idx.
- Build: `F:\smwos-work\sync\build_nx.sh DIR JOBS [options]`. No keys turned on in the game's toml.

<h1 align=center>smwos-nx</h1>

<p align=center>Spider-Man: Web of Shadows (Xbox 360) running natively on the Nintendo Switch, as a static recompilation.</p>

<p align=center><a href="https://github.com/Zumoly/smwos-nx/releases/download/v0.1.28/smwos-nx-teaser.mp4"><img src="https://github.com/Zumoly/smwos-nx/releases/download/v0.1.28/smwos-nx-teaser-preview.webp" width="640" alt="Swinging and fighting on a real Switch, with the ZR and Y prompts"></a></p>

The game's PowerPC code is translated to C++ and compiled for the Switch, and its Direct3D calls are drawn with deko3d. It
is not an emulator. The port is built on
[renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) by ChanseyIsTheBest.

> [!IMPORTANT]
> This repository holds **no game files and no code generated from the game**, and no ready-made NRO: a finished NRO
> contains the game's own recompiled code. You build it from your own Xbox 360 disc.

## State

Version 0.1.28 plays on a real console: menus, story missions, fights, swinging, saves, sound and rumble. In the last
session (17 minutes, handheld, the settings below) gameplay ran at a median of 29.9 fps with the cap at 30.

The game has not been played from start to finish on it. Known faults:

- The sticks, the D-pad and LB / RB keep the Xbox pictures in the button prompts.
- The shadow map's alpha-tested casters stop at its row 720.
- A shader variant the console has not met yet is compiled while you play, which can stop the picture for a second or two
  the first time. The result is kept on the SD card.

## What this port adds to the base

| Area | What |
| --- | --- |
| **Switch button prompts** | A / B and X / Y change places wherever the game shows them, inside texts too, so a prompt names the Switch button you press. LT / RT are redrawn as **ZL** (red) and **ZR** (blue), wider than the original so that the letters are easy to read. It is done as the textures are uploaded: the game's files are not changed. `input_xbox_layout = false` keeps the original letters |
| **Picture** | The renderer bound to this game's XDK (2.0.6995); the HUD, mission text, radar, health portrait and prompts, which the game writes straight into the GPU's command ring |
| **Speed** | Exact event pulses, short waits that end when a job group finishes, the main thread put first, native NEON audio mixing, kept index lists, dynamic resolution (540 to 720 lines, the HUD at full size) with a fast drop for explosions, link-time and profile-guided optimisation |
| **Controls** | One player on any controller; only the controller in use rumbles; a button map per player |
| **Cheats** | No damage, endless Spider Reflexes, all upgrades, strength, experience, game speed. All off until you turn them on |

[docs/smwos-notes.md](docs/smwos-notes.md) is the full log of the work, build by build, with the console measurements.

## Controls

| Buttons | What |
| --- | --- |
| Hold **-** (0.6 s) | The game menu, at the cheats. A short press is the game's own Back |
| **A+B+X+Y+L+R** | The game menu |

The face buttons work by position, as on an Xbox pad (the bottom button is Xbox A).

## On the SD card

```
/switch/smwos-nx/<your build>.nro
/switch/smwos-nx/game_root/          your disc's files: default.xex, amalga.toc, packs/, movies/, sound/ ...
/switch/smwos-nx/webshadows.toml     your options; written at the first start
```

The settings the figures above were measured with, in `webshadows.toml`:

```toml
msaa_level = 2
frame_cap = "30"
banjo_deko3d_draw_resolves = false
banjo_deko3d_barrier_merge = false
banjo_deko3d_barrier_lean = false
```

## Build

Windows, with LLVM clang and the Visual Studio Build Tools, [devkitPro](https://devkitpro.org) (devkitA64, libnx, deko3d) and
Python 3 with `xxhash` and `Pillow`. [docs/building.md](docs/building.md) is the base's guide and explains each step; it uses
Beautiful Katamari's names. `tools/pc_env.bat` and `tools/build_switch.bat` name the tool folders and a folder for temporary
files (its path must have no spaces): set them for your PC first.

The disc this was made with: title 41560815, media 638BF87A, version 0.0.0.1, no title update.

1. **The disc's files:** `python tools/extract_iso.py "your disc.iso" -o <folder>`, then make `app/assets` point at that folder.
2. **Code generation and the PC build:** `tools\build_host.bat`, then `set RENUT=ON` and `tools\build_pc.bat`.
3. **This game's inserts**, after every code generation, in this order:
   ```
   python tools/smwos_cheats_inserts.py
   python tools/smwos_phases_inserts.py
   python tools/smwos_audio_inserts.py
   python tools/smwos_buttons_inserts.py
   python tools/smwos_webs_inserts.py
   python tools/smwos_script_bool_inserts.py
   python tools/smwos_webmon_inserts.py
   python tools/hook_bypass_check.py
   ```
4. **Shaders:** `python tools/renut_shader_dump.py --image out/renut_image.bin --out out/renut_shader_dump` takes the 594 shaders of
   the executable. The rest (921 in all so far) are in the compressed packs and are captured as the game meets them: play, then
   add the `shader_capture` folder with `--dumps <folder>`. Build the PC version again after adding any, then run
   `powershell -File tools\switch_shaders.ps1` (with `RENUT_INCBIN_RELATIVE=0` set, or a link-time optimised build does not link).
5. **The NRO:** `tools\build_switch.bat`. For the fast one set `CMAKE_EXTRA=-DBANJO_SWITCH_LTO=ON`; profile-guided optimisation needs
   a training session of your own build (docs/building.md, section 4). The profile in `pgo-inplace/` fits only the source path
   it was made at.

These steps have been run on one PC only; a clean clone has not been built from scratch.

## Credits

- **[ChanseyIsTheBest](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base)**: the base this port is made from.
- **Zumoly**: this port.
- **[Tom Clay](https://github.com/rexglue/rexglue-sdk)**: the ReXGlue SDK, built on the work of the **[Xenia](https://xenia.jp)**
  team.
- **reNut and [masterspike52](https://github.com/masterspike52/reNut)**: the Direct3D-level renderer.
- **[StevensND](https://github.com/StevensND/nfsmw-nx)** (nfsmw-nx) and **[nebadasSwifty](https://github.com/nebadasSwifty/masseffect-nx)**
  (masseffect-nx): the Switch layer of the SDK and much of the method.
- **[hedge-dev](https://github.com/hedge-dev/XenosRecomp)**: XenosRecomp. **[plume](https://github.com/renderbag/plume)**,
  **[deko3d](https://github.com/devkitPro/deko3d)** and **[uam](https://github.com/devkitPro/uam)** by fincs, with SwitchWakerHD's
  patches.
- **[devkitPro](https://devkitpro.org) and [switchbrew](https://github.com/switchbrew/libnx)**: devkitA64 and libnx.
- **[KhronosGroup](https://github.com/KhronosGroup/SPIRV-Cross)**: SPIRV-Cross.
- Every port whose fixes the base carries, and the other libraries: the
  [base's own credits](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base#credits) and
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The port was written with Claude Code.

## Licence

GPL-3.0 ([LICENSE](LICENSE)), as the base, with the parts under other licences listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The first commit is the base at `5c5e409a`, unchanged; the ones after it are this
port's changes (2026).

A fan project, not connected with or approved by Activision, Shaba Games, Treyarch, Marvel, Microsoft or Nintendo. All names
belong to their owners.

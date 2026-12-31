// smwos-nx (2026-12-24): the game functions tools/smwos_audio_inserts.py, smwos_cheats_inserts.py, smwos_phases_inserts.py
// and smwos_webs_inserts.py put host code into, after code generation. tools/localize_native.py reads the app's sources for functions it may neither copy
// nor inline (Hooks): a machine copy is made before the inserts and would run without them. Included nowhere.
#pragma once
inline constexpr unsigned kSmwosInsertedFunctions[] = {
    0x82A68778, 0x82A63050, 0x82A6C428,              // the sound mixer's loops
    0x828A8828, 0x8256E1D0, 0x82591BF0, 0x82519CB8,  // the cheats
    0x826A4748, 0x82963600,                          // the frame's phases, a job group's end
    0x828BFD08,                                      // the web shooter's kill_web
    0x82977B08,                                      // the script interpreter (smwos_script_bool_inserts.py)
    0x82585DE8, 0x82585F08, 0x828BFDB0, 0x828BFC58, 0x8245E698, 0x8245E890,  // the web monitor (smwos_webmon_inserts.py)
};

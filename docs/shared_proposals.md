# Open points for names and types

What is known to be wrong or unclear in the code and is not changed yet. The proposals that stood here before (2026-11) are all
applied. Change one point per commit, with all users, and check the ROM.

## Declared more than once, with different types

`tools/dup_decls.py` lists all names with more than one declaration. These differ on purpose or for want of a better form:

- `NNS_SndPlayerSetSeqNo`: `s32` in `engine/menusound.h` (its callers need it to match), `u16` in `ui/widget/menu.h`.
- `SndVoice_Release`: different parameters in `ui/widget/menu.h` and `engine/sound/snd_seq.h`.
- `MakeMapScreen`: `(const void *, void *)` in `frame_set.cpp`, typed in `game/make_map_screen.h`.
- `GXi_DmaId`: declared in several headers and files, should stand once in `include/sdk/gx/gx.h`.
- `ab_check`, `ObjLiftPrioCheck`: the same declaration in two headers.

## Types that are not understood

- `RenderTargetDesc` +0x28 to +0x30 (perhaps a union), `KnifeTextReader.unk_0c`, the arrays of `MessageRequestWork` and `TelopWork`, the
  element type of `LobbyState.objects`.
- `SndEntry` looks like the library's stream type (`NNSSndStrm`), so `SndEntry_*` and `SndTrack_*` would be `NNS_SndStrm*`.
- `Entity`: `unk_16`, `unk_64`, `unk_69`, `unk_6b`, `unk_6c` mean something else in each actor. `PlayerData`: `unk_0a` blocks several
  things, its meaning is not clear.
- The second halfword of `data_0212c540` is a set of flags for enemies; nobody knows who sets it.

## Names that do not fit

Names that look wrong but stay, because they are original:

- `fade_native_init_*` (`fade_native.cpp`) sets up areas with random blocks and has nothing to do with fades. The original name of these
  functions is `native_init`; it occurs many times, so the project added the prefix (the module that stands before them in the ROM) and the
  address.
- `FATFSi_ConvertArcnameToSjis` only cuts each character to a byte and appends `:`. The name comes from the SDK library
  (`config/eur/sdk_matches.jsonl`).

Fields and data that can still be changed:

- `em29_scrollLimitsOut` and its neighbours hold limits of the affine scale, not of a scroll position.
- `moveScale` and `moveOffset` of `Vars_Tama10Parent` are the ring radius and phase of em2f (`stormRadius`, `stormPhase`).
- `GetObjNextFunction` and `CheckPosOnScreen` (GBA code) take the entity in r0, but some headers declare them without parameters,
  because some callers pass nothing.
- `res_chunk_b.cpp` declares `ResTable_Relocate` with a `void *` result, `res_table.cpp` defines it as `void`.

## Odd behaviour of the original game

The code matches the ROM, so these are not mistakes of the decompilation. Do not repair them.

- `effect_beam3_move` compares an 8-bit timer with 600, so the object is never removed.
- `Knife_Sound_Handle_stop` notes a stop or pause after a fade in `panFlags`, but the update looks for it in `flags`.
- `selectEndingLink` picks a player and then always stores player 0.
- `fade_native_init_046dd0` switches on a number from 0 to 7, so its case 8 never runs.
- `type0AttackPosSet` adds the y difference to x; `move3search` (em2a) negates a distance instead of taking its absolute value.
- `stagesel_tenku`: the loop over the players tests the flags of the local player each time.
- The fall into a hole (GBA code, 0x02086808) sets bit 0 of `statusFlags` in one register and stores another one without it.
- `PlFloorEndSwim` (GBA code) loads the bit 0x80 for `statusFlags` but stores the byte back without it.
- `TextRenderer::renderPictogram` can read a third entry of an array of two (modes 10 to 14, sub screen).

## Files

- `set0b.cpp` ends with the dispatcher of `set0c`, and `tama08.cpp` holds `tama09` and the dispatcher of `tama10`.
- `manual_toc_panel_init.cpp` and `manual_toc_panel.cpp` are one class. They can be joined when `ManualTocPanel_setup`, which lies
  between them, matches.
- Still split into single functions although they belong together: `record_init*`, `sndstate_start*`, `sndrange*`, `card_*`, `subtask_init*`.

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

None of these is an original name, so they can be changed.

| Name | What the code shows |
|---|---|
| `fade_native_init_*`, `fade_native.cpp` | Set-up of areas with random blocks, called through the area table; no fades |
| `Set52`, `set52_actions` | Dispatcher and table of actor set53; `set52_init`, `set52_move` and `set52_end` do belong to set52 |
| `set5c_update`, `Set55_Create` | Dispatches actor set5d, creates actor set56 |
| `parasw_typeDispatch`, `set1a_typeDispatch` | Dispatch the `taimatsu_puzzle` actors (set1c) and the `parasw` actors |
| `pot_typeDispatch`, `pot_typeHandlers` | Dispatch the objects of the opening and ending demos, no pots |
| `Boss_RunStateTable`, `Boss_GenericKnockbackB`, `Boss_NoOp` | Entry points of em10 to em12; nothing shows that they are bosses |
| `Entity_InitSpriteColor` | Sets up double-size affine drawing |
| `GameState_SetTrackVariant` | Sets `themeNo` |
| `Knife_getSaveBuffer` | Returns `saveLoadState`, not the buffer |
| `Knife_writeHeaderBlock` | Writes the system block (entry 7) and ignores its argument |
| `em2f_mapFlag` | The fade code uses it as a mask of palettes to upload |
| `fileSelUIView_moveInReturn`, `fileSelUIView_moveOut` | The first slides the view out to the left, the second slides the objects in |
| `EXT_TestResetCounter` | Static initializer of `paneClassInfo` |
| `FATFSi_ConvertArcnameToSjis` | Cuts each character to a byte and appends `:`, converts nothing |
| `Ctrl_isSlotGroup`, `ResRef_GetWord` | Tests the default DMA channel; returns the content of the current frame |
| `CopyBytes`, `Mem_Set` and neighbours | `memcpy`, `memset` and `memcmp` of the C library |

Fields and parameters:

- em17 `carryFlag` and `carryTimer` hold its flight from the player, em19 `em19_poseTable` holds hit types, em08 `flashTimer` times a sound.
- em2f `stormTimer` is the radius of the storm ring, `stormAngle` its phase.
- `subPosX` and `subPosY` in `em28.h` and `em29.h` are the affine scale.
- `isBg` of the `TextRenderer` getters means the main screen, `charSize` of the `set_bg_char_*` functions is a character number, `resume` of
  `pauseSlot` is 1 to pause.
- `EL_GetGlobalAdr` and `ElGlobalAdrThunk` name their parameters `offset, size`; they are size and alignment. `volume` of `volumeSet` is a
  song number.
- `res_chunk_b.cpp` declares `ResTable_Relocate` with a `void *` result, `res_table.cpp` defines it as `void`.
- `FS_OpenFileDirect` in `fs_file.h` names its last parameters `bottom, id, top`; the code uses them as start, end and file id.

## Odd behaviour of the original game

The code matches the ROM, so these are not mistakes of the decompilation. Do not repair them.

- `effect_beam3_move` compares an 8-bit timer with 600, so the object is never removed.
- `Knife_Sound_Handle_stop` notes a stop or pause after a fade in `panFlags`, but the update looks for it in `flags`.
- `selectEndingLink` picks a player and then always stores player 0.
- `fade_native_init_046dd0` switches on a number from 0 to 7, so its case 8 never runs.
- `type0AttackPosSet` adds the y difference to x; `move3search` (em2a) negates a distance instead of taking its absolute value.
- `stagesel_tenku`: the loop over the players tests the flags of the local player each time.
- `TextRenderer::renderPictogram` can read a third entry of an array of two (modes 10 to 14, sub screen).

## Files

- `set0b.cpp` ends with the dispatcher of `set0c`, and `tama08.cpp` holds `tama09` and the dispatcher of `tama10`.
- `manual_toc_panel_init.cpp` and `manual_toc_panel.cpp` are one class. They can be joined when `ManualTocPanel_setup`, which lies
  between them, matches.
- Still split into single functions although they belong together: `record_init*`, `sndstate_start*`, `sndrange*`, `card_*`, `subtask_init*`.

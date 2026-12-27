# Open points for shared names and types

What is known to be wrong or unclear in shared code and is not changed yet. The proposals that stood here before (2026-11) are all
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

## Names that are doubtful

- `Ctrl_isSlotGroup` tests the default DMA channel, `ResRef_GetWord` returns the content of the current frame.
- `CopyBytes`, `Mem_Set` and their neighbours are `memcpy`, `memset` and `memcmp` of the C library.

## Files

- `set0b.cpp` ends with the dispatcher of `set0c`, and `tama08.cpp` holds `tama09` and the dispatcher of `tama10`.
- `manual_toc_panel_init.cpp` and `manual_toc_panel.cpp` are one class. They can be joined when `ManualTocPanel_setup`, which lies
  between them, matches.
- Still split into single functions although they belong together: `record_init*`, `sndstate_start*`, `sndrange*`, `card_*`, `subtask_init*`.

#ifndef GAME_FADE_NATIVE_H
#define GAME_FADE_NATIVE_H

// Lists of the frame set-ups (frameXX.cpp) that are still extracted from the ROM.

#include "engine/functions.h"

// RandomBlockSet lists (rodata, 0xff-separated entries) read by the frame set-ups.
extern const u8 nativeInitList_6f52[];
extern const u8 nativeInitList_6f57[];
extern const u8 nativeInitList_6f5c[];
extern const u8 nativeInitList_932e[];
extern const u8 nativeInitList_9340[];
extern const u8 nativeInitList_9349[];
extern const u8 nativeInitList_9352[];
extern const u8 nativeInitList_935b[];
extern const u8 nativeInitList_9364[];
extern const u8 nativeInitList_b694[];
extern const u8 nativeInitList_b699[];
extern const u8 nativeInitList_b69e[];
extern const u8 nativeInitList_b6a3[];
extern const u8 nativeInitList_f23a[];
extern const u8 nativeInitList_f23d[];
extern const u8 nativeInitList_f240[];
extern const u8 nativeInitList_f243[];
extern const u8 nativeInitList_f7c6[];
extern const u8 nativeInitList_f7c9[];
extern const u8 nativeInitList_f7cc[];
extern const u8 nativeInitList_fb76[];

// Shared rodata lists used by frame42_native_init (also referenced from elsewhere, so not renamed)
extern const u8 data_020f9c7c[];
extern const u8 data_020f9c7f[];
extern const u8 data_020f9c82[];
extern const u8 data_020f9c85[];
extern const u8 data_020f9c88[];

// Cell position pairs (u16 x, u16 y) passed to write_cell (frame18.cpp)
extern u16 cellPos_c0fe[];
extern u16 cellPos_c102[];
extern u16 cellPos_c106[];
extern u16 cellPos_c10a[];
extern u16 cellPos_c10e[];
extern u16 cellPos_c112[];
extern u16 cellPos_c116[];

// Event lists (0xffff terminated) passed to MultiEventSet
extern u16 eventList_e2f8[];
extern u16 eventList_e302[];
extern u16 eventList_e30c[];
extern u16 eventList_e316[];
extern u16 eventList_e320[];
extern u16 eventList_e32a[];
extern u16 eventList_e334[];
extern u16 eventList_e33e[];

// Functions of other units (original signatures from original_names.tsv)
void MultiEventSet(u16 *list, u8 a, u8 b, u8 c);

#endif

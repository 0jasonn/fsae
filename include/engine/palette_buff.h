#ifndef ENGINE_PALETTE_BUFF_H
#define ENGINE_PALETTE_BUFF_H

#include "types.h"

// Main palette buffer (mainPaletteBuffer, 0x400 bytes: 0x100 BG colours, then 0x100 OBJ colours, 16 per slot). CgTrans
// uploads the slots selected by data_02134918 to 0x05000000; entry 0 is the backdrop colour; MakeFadeBuff256 fades the
// BG half. The symbols data_02135640 and data_02135840 are entries 0x50 (BG slot 5) and 0x150 (OBJ slot 5).
extern u16 mainPaletteBuffer[0x200];

// Translated (faded) copy of the main palette (fadedPaletteBuffer, 0x400 bytes, same layout), uploaded by CgTrans instead of
// mainPaletteBuffer when data_02134904 selects slots.
extern u16 fadedPaletteBuffer[0x200];

// Palette upload buffer (data_0216fd04, 0x400 bytes up to data_02170104): opening.cpp fills it and copies it (or
// data_02170104, chosen by paletteFade.bufferSelect) to 0x06896000.
extern u16 data_0216fd04[0x200];

// Transfer masks of the vertical blank, set by Change_Buffer and cleared by CgTrans and CgSubTrans.
extern u32 data_02134904; // palette slots to upload from the translated palette (fadedPaletteBuffer), 0 when none
extern u32 data_02134908; // pending value of data_02134928
extern u32 data_02134918; // palette slots to upload from the plain palette (mainPaletteBuffer)
extern u32 data_02134928; // 0x20-byte blocks CgSubTrans copies (one bit per block)

#endif

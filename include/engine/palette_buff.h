#ifndef ENGINE_PALETTE_BUFF_H
#define ENGINE_PALETTE_BUFF_H

#include "types.h"

// Main palette buffer (mainPaletteBuffer, 0x400 bytes: 0x100 BG colours, then 0x100 OBJ colours, 16 per slot). CgTrans
// uploads the slots selected by plttUploadMainMask to 0x05000000; entry 0 is the backdrop colour; MakeFadeBuff256 fades the
// BG half. The symbols data_02135640 and data_02135840 are entries 0x50 (BG slot 5) and 0x150 (OBJ slot 5).
extern u16 mainPaletteBuffer[0x200];

// Translated (faded) copy of the main palette (fadedPaletteBuffer, 0x400 bytes, same layout), uploaded by CgTrans instead of
// mainPaletteBuffer when plttUploadFadedMask selects slots.
extern u16 fadedPaletteBuffer[0x200];

// Palette upload buffer (openingBgScreen, 0x400 bytes up to fadedBgScreen): opening.cpp fills it and copies it (or
// fadedBgScreen, chosen by paletteFade.bufferSelect) to 0x06896000.
extern u16 openingBgScreen[0x200];

// Transfer masks of the vertical blank, set by Change_Buffer and cleared by CgTrans and CgSubTrans.
extern u32 plttUploadFadedMask; // palette slots to upload from the translated palette (fadedPaletteBuffer), 0 when none
extern u32 cgSubTransPendingMask; // pending value of cgSubTransMask
extern u32 plttUploadMainMask; // palette slots to upload from the plain palette (mainPaletteBuffer)
extern u32 cgSubTransMask; // 0x20-byte blocks CgSubTrans copies (one bit per block)

// Copy queued by SetDataVBlank for the next CgTrans.
typedef struct CgTransferEntry {
    /* 00 */ const void *source;
    /* 04 */ void *dest;
    /* 08 */ u32 size;
} CgTransferEntry;
extern u8 vblankCopyCount; // number of queued copies
extern CgTransferEntry vblankCopyQueue[];

extern const u16 *colorAdjustTable; // selected colour adjust table (3 x 32: red, green, blue), NULL for none

#endif

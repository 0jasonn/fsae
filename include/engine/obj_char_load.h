#ifndef ENGINE_OBJ_CHAR_LOAD_H
#define ENGINE_OBJ_CHAR_LOAD_H

#include "global.h"

// Character data block loaded into texture or OBJ VRAM (provisional layout from the loader).
typedef struct ObjCharData {
    /* 00 */ u16 widthPx;
    /* 02 */ u16 heightPx;
    /* 04 */ u32 pixelFmt;
    /* 08 */ u32 mappingBits; // OBJ tile mapping bits for DISPCNT, 0 when the size fields are plain pixel sizes
    /* 0c */ u32 unk_0c;
    /* 10 */ u32 size; // bytes of data
    /* 14 */ void *data;
} ObjCharData;

// Record the loader fills in for a loaded character block; its first three words are VRAM offset slots
// (Slots_Set) indexed by the target.
typedef struct ObjCharEntry {
    /* 00 */ s32 slots[3];
    /* 0c */ u32 sizeClassHeight;
    /* 10 */ u32 sizeClassWidth;
    /* 14 */ u32 fmt;
    /* 18 */ u32 bExtendedPlt;
    /* 1c */ u32 loaded;
    /* 20 */ u32 mappingBits;
} ObjCharEntry;

// ObjChar_Load(void *data, s32 vramOffset, s32 target, s32 *entry) is declared in engine/functions.h: data is an ObjCharData,
// entry an ObjCharEntry; target 0 = texture, 1 = main OBJ, 2 = sub OBJ.

#endif

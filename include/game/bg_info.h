#ifndef GAME_BG_INFO_H
#define GAME_BG_INFO_H

#include "types.h"
#include "engine/screen_globals.h" // BGInfo
#include "engine/functions.h"

// Declarations used by the implementer E files in src/wip/E (not yet in engine/functions.h).

extern "C" void subtask_dialogDelete(void);                     // 0x020ac308
extern "C" u32 getResourceSize(u32 index, u8 kind);             // 0x020ac40c
extern "C" void *getResourceData(u32 index, u8 kind);           // 0x020ac3d0
extern "C" void initScrWithLoad(BGInfo *bg, u32 unused, s32 index); // 0x020ac64c

extern "C" void initObjWithLoadVram(OBJInfo *obj, s32 index1, u32 size1, s32 index2, u32 size2); // 0x020ac6b0
extern "C" void initCellAnimation(OBJInfo *obj, s32 index1, s32 index2);                              // 0x020ac7dc
extern "C" void initBgWithLoadVram(BGInfo *bg, u32 layer, s32 charIndex, s32 palIndex, s32 scrIndex, u32 flags);
extern "C" void initBgCharWithLoadVram(BGInfo *bg, u32 layer, s32 index, u32 offset, u32 freeFlag);

extern "C" s32 Knife_Message_i_IsExText(u32 textId);             // 0x020a3134

extern u8 data_02117e60[]; // word written by subtask_dialogDelete

#endif

#ifndef ACTOR_ENEMY_DEMO_LOADER_H
#define ACTOR_ENEMY_DEMO_LOADER_H

// Declarations for the demo and staff roll loaders (YouseiDemoLoad, StaffrollLoad) of implementer B.
// Linkage follows the symbol names in config/eur/arm9/symbols.txt: plain names are extern "C", mangled ones are C++.

#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// FRAME_INFO_ (original name): one frame record, read by MPlayerSet, FrameSet and MultiRoomInit
typedef struct FRAME_INFO_ {
    /* 00 */ u8 frameNo;
    /* 01 */ u8 roomNo;
    /* 02 */ u8 partCount;    // number of parts placed in the frame
    /* 03 */ u8 keyPartFlags;   // copied to gameState.keyPartFlags
    /* 04 */ u8 partPos[8];    // (x, y) of each part in cells
    /* 0c */ u8 startCells[8]; // (x, y) start cell of each player (MPlayerSet)
    /* 14 */ const u32 *infoRows;
} FRAME_INFO_;

void MultiRoomInit(u16 roomNo);                           // original MultiRoomInit(unsigned short), 0x02056f4c
void MPlayerSet(FRAME_INFO_ *frame);                      // C++ linkage, original MPlayerSet(FRAME_INFO_*), 0x0204c950
void MultiEventSet(u16 *list, u8 a, u8 b, u8 c);          // original MultiEventSet(unsigned short*, unsigned char x3), 0x0204602c
void MultiRoomSet(void);                                  // original MultiRoomSet(), 0x020572b4

extern FRAME_INFO_ staffrollFrameInfo;                   // ROM frame record used by StaffrollLoad (staffrollFrameInfo)
extern FRAME_INFO_ *youseiFrameTable[];                  // frame record table indexed by gameState.unk_01 (youseiFrameTable)
extern const u32 *areaInfoTables[];                        // info table, one row pointer per area (see src/engine/info.cpp)
#include "engine/vblank_request.h"

#endif

#ifndef ENGINE_SOUND_SNDSYS_API_H
#define ENGINE_SOUND_SNDSYS_API_H

// Functions defined in src/engine/sndsys*.cpp.

#include "engine/entity.h"

extern "C" {
s32 NNS_SndArcLoadSeq(void *obj, s32 value);
s32 SndSys_StartSlot(s32 slotIndex, void *record, u32 size);
BOOL SndState_SetupPlayers(void *record);
void SndSys_StopActiveTimer(void);
void SndSys_StopAll(void);
}

// Sound system state.
typedef struct SndSysState {
    /* 00 */ s8 bufferIndex; // which of the two driver buffers is current (negative is treated as 1)
    /* 01 */ u8 unk_01[3];
    /* 04 */ s32 initialized; // nonzero until the first swap
    /* 08 */ u32 commandTag; // tag of the last command queued by this module
    /* 0c */ s32 initializing;
    /* 10 */ void *onExitA;
    /* 14 */ s32 onExitAArg;
    /* 18 */ u8 unk_18[8];
    /* 20 */ void *onExitB;
    /* 24 */ s32 onExitBArg;
} SndSysState;
extern "C" SndSysState sndSysState;

#endif

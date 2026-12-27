#ifndef ENGINE_SOUND_SNDSYS_API_H
#define ENGINE_SOUND_SNDSYS_API_H

// Functions defined in src/engine/sndsys*.cpp.

#include "engine/entity.h"

extern "C" {
s32 NNS_SndArcLoadSeq(void *obj, s32 value);
s32 NNS_SndPlayerCreateHeap(s32 slotIndex, void *record, u32 size);
BOOL NNS_SndArcPlayerSetup(void *record);
void SndCapture_BeginSleep(void);
void NNS_SndStopSoundAll(void);
}

// Sound system state.
typedef struct SndSysState {
    /* 00 */ s8 bufferIndex; // which of the two driver buffers is current (negative is treated as 1)
    /* 01 */ u8 unk_01[3];
    /* 04 */ s32 initialized; // nonzero until the first swap
    /* 08 */ u32 commandTag; // tag of the last command queued by this module
    /* 0c */ s32 initializing;
    /* 10 */ void *preSleepCallback;
    /* 14 */ s32 preSleepArg;
    /* 18 */ u8 unk_18[8];
    /* 20 */ void *postSleepCallback;
    /* 24 */ s32 postSleepArg;
} SndSysState;
extern "C" SndSysState sndSysState;

#endif

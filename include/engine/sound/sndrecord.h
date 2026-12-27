#ifndef ENGINE_SOUND_SNDRECORD_H
#define ENGINE_SOUND_SNDRECORD_H

#include "engine/functions.h"
#include "global.h"

// Record with the heap it allocates from at +0 and a list at +4.
typedef struct SndRecord {
    /* 00 */ void *heap;
    /* 04 */ u8 list[0x18 - 0x04];
} SndRecord;

#ifdef __cplusplus
extern "C"
#endif
s32 SndRecord_Create(SndRecord *record, void *heap);
#ifdef __cplusplus
extern "C"
#endif
s32 SndRecord_Alloc(SndRecord *record);
#ifdef __cplusplus
extern "C"
#endif
void NNS_SndHeapClear(SndRecord *record);
#ifdef __cplusplus
extern "C" {
#endif
void *NNS_SndHeapCreate(void *base, u32 size);
void *NNS_SndHeapAlloc(void *record, u32 size, void *callback, void *data, s32 index2);
void SndRecord_InitSection(void *list);
void SndSys_FlushAndWait(void);
#ifdef __cplusplus
}
#endif

#endif

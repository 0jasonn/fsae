#ifndef ENGINE_SOUND_SND_SEQ_H
#define ENGINE_SOUND_SND_SEQ_H

#include "engine/functions.h"
#include "sdk/snd/snd_command.h"  // TwlSDK SND command API (and OS_InitMutex)
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndvoice.h"
#include "engine/sound/sndlink.h"

#ifdef __cplusplus
extern "C" {
#endif
void SndVoice_Release(SndVoice *voice);
void SndVoice_Reset(SndVoice *voice);
void SndVoice_InsertGlobal(SndVoice *voice);
void SndVoice_InsertSorted(SndList *list, SndVoice *voice);
void NNS_SndHandleReleaseSeq(void * volatile *ref);
void SndVoice_Stop(SndVoice *voice);
SndVoice *SndVoice_Allocate(s32 priority);
extern SndList sndVoiceFreeList;
extern const s16 sndDecibelSquareTable[]; // src/engine/sound/decibel_square_table.cpp
void NNS_FndInsertListObject(SndList *list, u8 *before, void *node);
void SndVoice_SetPriority(SndVoice *voice, u8 priority);
#ifdef __cplusplus
}
#endif

#endif

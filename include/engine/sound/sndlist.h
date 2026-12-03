#ifndef ENGINE_SOUND_SNDLIST_H
#define ENGINE_SOUND_SNDLIST_H

#include "engine/functions.h"
#include "global.h"

// Twelve-byte intrusive list header. stride is the byte offset of each node's
// previous/next links. The counted buffer view below adds a capacity word.
typedef struct SndListLinks {
    /* 00 */ u8 *first;
    /* 04 */ u8 *last;
    /* 08 */ u16 count;
    /* 0a */ u16 stride;
} SndListLinks;

struct SndList : SndListLinks {
    /* 0c */ u32 capacity;
};

extern "C" void *SndList_GetEntry(void *owner, s32 index);
extern "C" s32 SndList_GetEntryCount(void *owner);
extern "C" void SndList_Clear(SndList *list);
extern "C" void SndList_Setup(SndList *list, u8 *last, u32 capacity);
extern "C" u8 *SndList_GetCurrent(SndList *list);
extern "C" void SndList_Advance(SndList *list);
extern "C" s32 SndList_IsFull(SndList *list);
extern "C" void SndList_Init(SndListLinks *list, s32 stride);
extern "C" void SndList_AddFirst(SndListLinks *list, u8 *node);
extern "C" void SndList_Append(SndListLinks *list, u8 *node);
extern "C" void SndList_Prepend(SndListLinks *list, u8 *node);

#endif

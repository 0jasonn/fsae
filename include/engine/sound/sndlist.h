#ifndef ENGINE_SOUND_SNDLIST_H
#define ENGINE_SOUND_SNDLIST_H

#include "engine/functions.h"
#include "global.h"

// Twelve-byte intrusive list header. stride is the byte offset of each node's previous/next links.
typedef struct SndList {
    /* 00 */ u8 *first;
    /* 04 */ u8 *last;
    /* 08 */ u16 count;
    /* 0a */ u16 stride;
} SndList;

// A value that moves in a straight line from origin to target within frame updates (volumes are stored << 8)
typedef struct SndFader {
    /* 00 */ s32 origin;
    /* 04 */ s32 target;
    /* 08 */ s32 counter; // updates done so far
    /* 0c */ s32 frame;   // updates the whole change takes
} SndFader;

#ifdef __cplusplus
extern "C"
#endif
void *NNSi_SndSeqArcGetSeqInfo(void *owner, s32 index);
#ifdef __cplusplus
extern "C"
#endif
s32 NNSi_SndSeqArcGetSeqCount(void *owner);
#ifdef __cplusplus
extern "C"
#endif
void SndFader_Init(SndFader *fader);
#ifdef __cplusplus
extern "C"
#endif
void SndFader_Set(SndFader *fader, s32 target, s32 frame);
#ifdef __cplusplus
extern "C"
#endif
s32 SndFader_Get(SndFader *fader);
#ifdef __cplusplus
extern "C"
#endif
void SndFader_Update(SndFader *fader);
#ifdef __cplusplus
extern "C"
#endif
s32 SndFader_IsFinished(SndFader *fader);
#ifdef __cplusplus
extern "C"
#endif
void NNS_FndInitList(SndList *list, s32 stride);
#ifdef __cplusplus
extern "C"
#endif
void List_SetFirstObject(SndList *list, u8 *node);
#ifdef __cplusplus
extern "C"
#endif
void NNS_FndAppendListObject(SndList *list, u8 *node);
#ifdef __cplusplus
extern "C"
#endif
void NNS_FndPrependListObject(SndList *list, u8 *node);

#endif

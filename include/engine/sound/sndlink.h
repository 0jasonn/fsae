#ifndef ENGINE_SOUND_SNDLINK_H
#define ENGINE_SOUND_SNDLINK_H

#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"

// Link words of a node in an intrusive SndList: they sit at node + list->stride (prev at +0, next at +4).
typedef struct SndLink {
    u8 *prev;
    u8 *next;
} SndLink;

extern "C" void LinkList_Remove(void *list, void *node);
extern "C" u8 *LinkList_Next(SndListLinks *list, u8 *node);
extern "C" u8 *SndList_GetPrev(SndListLinks *list, u8 *node);

#endif

#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndlink.h"
#include "engine/menusound.h"

// Owner with a counted array of sequences: the head of a sequence archive file.
typedef struct SndListOwner {
    /* 00 */ u8 unk_00[0x1c];
    /* 1c */ s32 entryCount;
    /* 20 */ MenuSoundEntry entries[1];
} SndListOwner;

// SndList_GetEntryCount: the number of entries of the owner.
s32 SndList_GetEntryCount(void *owner) {
    return ((SndListOwner *)owner)->entryCount;
}

// SndList_GetEntry: returns entry index of the owner, or 0 when the index is out of range or the entry is free.
extern "C" void *SndList_GetEntry(void *owner, s32 index);
void *SndList_GetEntry(void *owner, s32 index) {
    SndListOwner *list;
    MenuSoundEntry *entry;

    list = (SndListOwner *)owner;
    if (index < 0) {
        return 0;
    }
    if ((u32)index >= (u32)list->entryCount) {
        return 0;
    }
    entry = &list->entries[index];
    if (entry->fileIndex == -1) {
        return 0;
    }
    return entry;
}

// SndFader_Init: clears the fader.
void SndFader_Init(SndFader *fader) {
    fader->target = 0;
    fader->origin = 0;
    fader->frame = 0;
    fader->counter = 0;
}

// SndFader_Set: starts a change from the current value to target that takes frame updates.
void SndFader_Set(SndFader *fader, s32 target, s32 frame) {
    fader->origin = SndFader_Get(fader);
    fader->target = target;
    fader->frame = frame;
    fader->counter = 0;
}

// SndFader_Get: the current value: target when all updates are done, otherwise the point between origin and target
// that belongs to the update counter.
s32 SndFader_Get(SndFader *fader) {
    s32 counter;
    s32 frame;
    s32 origin;

    frame = fader->frame;
    counter = fader->counter;
    if (counter >= frame) {
        return fader->target;
    }
    origin = fader->origin;
    return origin + (counter * (fader->target - origin)) / frame;
}

// SndFader_Update: advances the fader by one update until it is done.
void SndFader_Update(SndFader *fader) {
    s32 counter;

    counter = fader->counter;
    if (counter < fader->frame) {
        fader->counter = counter + 1;
    }
}

// SndFader_IsFinished: returns 1 when the target has been reached.
s32 SndFader_IsFinished(SndFader *fader) {
    return fader->counter >= fader->frame;
}

// SndList_Init: empties the list and sets its node stride.
void SndList_Init(SndList *list, s32 stride) {
    list->first = 0;
    list->last = 0;
    list->count = 0;
    list->stride = (u16)stride;
}

// SndList_AddFirst: adds the first node. Its link words (at the stride) are cleared.
void SndList_AddFirst(SndList *list, u8 *node) {
    u16 stride;
    u16 count;

    stride = list->stride;
    ((SndLink *)(node + stride))->next = 0;
    ((SndLink *)(node + stride))->prev = 0;
    count = list->count;
    list->first = node;
    list->last = node;
    list->count = count + 1;
}

// SndList_Append: appends a node after the last one (the first node when the list is empty).
void SndList_Append(SndList *list, u8 *node) {
    u16 stride;
    u8 *last;
    u16 count;

    if (list->first == 0) {
        SndList_AddFirst(list, node);
        return;
    }
    stride = list->stride;
    last = list->last;
    ((SndLink *)(node + stride))->prev = last;
    ((SndLink *)(node + stride))->next = 0;
    ((SndLink *)(list->last + list->stride))->next = node;
    count = list->count;
    list->last = node;
    list->count = count + 1;
}

// SndList_Prepend: puts a node before the first one (the first node when the list is empty).
void SndList_Prepend(SndList *list, u8 *node) {
    u16 stride;
    u16 count;

    if (list->first == 0) {
        SndList_AddFirst(list, node);
        return;
    }
    stride = list->stride;
    ((SndLink *)(node + stride))->prev = 0;
    ((SndLink *)(node + stride))->next = list->first;
    ((SndLink *)(list->first + list->stride))->prev = node;
    count = list->count;
    list->first = node;
    list->count = count + 1;
}

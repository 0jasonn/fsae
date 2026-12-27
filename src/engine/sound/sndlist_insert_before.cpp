#include "engine/sound/snd_seq.h"
#include "engine/sound/sndlink.h"

// Inserts node immediately before before, or appends it when before is null.
extern "C" void SndList_InsertBefore(SndList *list, u8 *before, void *nodeArg) {
    u8 *node = (u8 *)nodeArg;
    u16 stride;
    SndLink *beforeLink;
    SndLink *nodeLink;
    SndLink *previousLink;

    if (before == 0) {
        SndList_Append(list, node);
        return;
    }
    if (before == list->first) {
        SndList_Prepend(list, node);
        return;
    }
    stride = list->stride;
    beforeLink = (SndLink *)(before + stride);
    nodeLink = (SndLink *)(node + stride);
    previousLink = (SndLink *)(beforeLink->prev + stride);
    nodeLink->prev = beforeLink->prev;
    nodeLink->next = before;
    previousLink->next = node;
    ((SndLink *)(before + list->stride))->prev = node;
    list->count++;
}

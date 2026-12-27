#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndlink.h"
#include "engine/sound/sndtrack.h"
#include "engine/sound/sndvoice.h"

// Entry of the command lists
typedef struct SndTrackCommand {
    SndLink link;
    SndTrack *track; // 0x08
} SndTrackCommand;

extern "C" {
extern SndList sndTrackFreeCommandList; // pending list that matched nodes are queued on
void SndPending_AppendLocked(u8 *node);
}

// SndTrack_ReleaseCounted: decrements the track's counter and releases its channels when the counter reaches zero.
void SndTrack_ReleaseCounted(SndTrack *track) {
    if (track->counter == 0) {
        return;
    }
    track->counter = track->counter - 1;
    if (track->counter != 0) {
        return;
    }
    SndEntry_ReleaseChannels(&track->entry);
}

// SndTrack_RemoveCommands: with interrupts off, unlinks every node of the list whose track equals key and queues it on
// the pending list.
void SndTrack_RemoveCommands(SndList *list, s32 key) {
    u32 irq;
    u8 *node;
    u8 *next;

    irq = OS_DisableInterrupts();
    node = NNS_FndGetNextListObject(list, 0);
    if (node != 0) {
        do {
            next = NNS_FndGetNextListObject(list, node);
            if (((SndTrackCommand *)node)->track == (SndTrack *)key) {
                NNS_FndRemoveListObject(list, node);
                SndPending_AppendLocked(node);
            }
            node = next;
        } while (node != 0);
    }
    OS_RestoreInterrupts(irq);
}

// SndPending_AppendLocked: appends the node to the pending list with interrupts off.
extern "C" void SndPending_AppendLocked(u8 *node);
void SndPending_AppendLocked(u8 *node) {
    u32 irq;

    irq = OS_DisableInterrupts();
    NNS_FndAppendListObject(&sndTrackFreeCommandList, node);
    OS_RestoreInterrupts(irq);
}

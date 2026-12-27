#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndtrack.h"
#include "engine/sndtrack.h"
#include "engine/sound/sndlist.h"
#include "sdk/os/os_mutex.h"
#include "engine/sound/sndlink.h"
#include "engine/sound/sndvoice.h"

// The stream player of the sound library: four players (sndTrackTable) that each run a stream (SndEntry) with a volume
// fader, their per-frame update and stopping, and the list of pending stream commands.

// SndTrack_StopAll: runs SndTrack_FadeOut with count on each active track of the table.
void SndTrack_StopAll(s32 count) {
    s32 i;
    SndTrack *track;

    for (i = 0; i < 4; i++) {
        track = &sndTrackTable[i];
        if (((s32)(track->flags << 31) >> 31) != 0) {
            SndTrack_FadeOut(track, count);
        }
    }
}

// SndTrack_UpdateAll (0x020c1a7c): per-frame update of the four sound tracks. An active track with a sequence starts
// it once its start data is ready; a started track advances its fader, recalculates its volume from the level table
// and, when the fade is done, finishes
void SndTrack_UpdateAll(void) {
    SndTrack *track;
    s32 i;
    s32 volume;
    s32 levelA;

    for (i = 0; i < 4; i++) {
        track = &sndTrackTable[i];
        if (((s32)(track->flags << 31) >> 31) == 0) {
            continue;
        }
        if (track->seq == 0) {
            ((void (*)(SndTrack *))SndTrack_Finish)(track);
            continue;
        }
        if (((s32)(track->flags << 29) >> 31) != 0 && track->startData != 0) {
            SndEntry_Start(&track->entry);
            track->flags |= 2;
            track->flags &= ~4;
        }
        if (((s32)(track->flags << 30) >> 31) == 0) {
            continue;
        }
        SndFader_Update(&track->fader);
        levelA = sndDecibelSquareTable[track->levelIndexA];
        volume = sndDecibelSquareTable[track->levelIndexB] + (sndDecibelSquareTable[SndFader_Get(&track->fader) >> 8] - -levelA);
        if (volume != track->lastVolume) {
            SndEntry_ApplyVolumes(&track->entry, volume);
            track->lastVolume = volume;
        }
        if (((s32)(track->flags << 28) >> 31) == 0) {
            continue;
        }
        if (SndFader_IsFinished(&track->fader) == 0) {
            continue;
        }
        ((void (*)(SndTrack *))SndTrack_Finish)(track);
    }
}

// SndTrack_Reset: releases the track's handle word and clears flag bits 0 to 2.
void SndTrack_Reset(SndTrack *track) {
    if (track->handle != 0) {
        *track->handle = 0;
        track->handle = 0;
    }
    track->flags &= ~1;
    track->flags &= ~4;
    track->flags &= ~2;
}

// SndTrack_FadeOut: when the track is running and count is not zero, fades it out in count updates and sets flag
// bit 3. Otherwise it only calls SndTrack_Finish with the running flag (0 or -1).
void SndTrack_FadeOut(SndTrack *track, s32 count) {
    s32 running;

    running = (s32)(track->flags << 30) >> 31;
    if (running == 0) {
        SndTrack_Finish(track, running);
        return;
    }
    if (count == 0) {
        SndTrack_Finish(track, running);
        return;
    }
    SndFader_Set(&track->fader, 0, count);
    track->priority = 0;
    track->flags |= 8;
}

extern "C" {
extern OsMutex sndTrackMutex; // the sound mutex
}

// SndTrack_Finish: with the sound mutex and the second track mutex held, stops the track's pending entry (flag bit 1),
// calls its update callback (flag bit 0) and stops the track. The second argument is not used.
extern "C" void SndTrack_Finish(SndTrack *track, s32 unused);
void SndTrack_Finish(SndTrack *track, s32 unused) {
    OS_LockMutex(&sndTrackMutex);
    if (sndTrackThreadState[1] != 0) {
        OS_LockMutex((OsMutex *)((u8 *)sndTrackThreadState[1] + 0x10c8));
    }
    if (((s32)(track->flags << 30) >> 31) != 0) {
        SndEntry_StopIfPending(&track->entry);
    }
    if (((s32)(track->flags << 31) >> 31) != 0) {
        ((void (*)(SndTrack *))track->updateCallback)(track);
    }
    SndTrack_Stop(track);
    OS_UnlockMutex(&sndTrackMutex);
    if (sndTrackThreadState[1] != 0) {
        OS_UnlockMutex((OsMutex *)((u8 *)sndTrackThreadState[1] + 0x10c8));
    }
}

// SndTrack_Stop: for an active track, releases its counter, calls its stop callback, removes its pending nodes from the
// two track lists (the second one at the list of sndTrackThreadState + 0x10e0 when that is set) and resets it.
void SndTrack_Stop(SndTrack *track) {
    if (((s32)(track->flags << 31) >> 31) == 0) {
        return;
    }
    SndTrack_ReleaseCounted(track);
    ((void (*)(SndTrack *))track->stopCallback)(track);
    SndTrack_RemoveCommands(&sndTrackCommandList, (s32)track);
    if (sndTrackThreadState[1] != 0) {
        SndTrack_RemoveCommands((SndList *)(sndTrackThreadState[1] + 0x10e0), (s32)track);
    }
    SndTrack_Reset(track);
}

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

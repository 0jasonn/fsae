#include "engine/functions.h"
#include "global.h"
#include "engine/sound/snd_seq.h"
#include "engine/sound/sndvoice.h"
#include "engine/sound/sndentry.h"

// SndVoice_StopWithFade: an active voice (state nonzero) with a flag gets its volume faded out in that many updates, its
// priority cleared and its state set to 2. A zero flag stops the voice instead.
extern "C" void SndVoice_StopWithFade(SndVoice *voice, s32 flag);
void SndVoice_StopWithFade(SndVoice *voice, s32 flag) {
    if (voice == 0 || voice->state == 0) {
        return;
    }
    if (flag == 0) {
        SndVoice_Stop(voice);
        return;
    }
    SndFader_Set(&voice->fader, 0, flag);
    SndVoice_SetPriority(voice, 0);
    voice->state = 2;
}

// SndVoice_SetPaused: pauses or resumes the voice's sequence when the flag differs from the stored one.
void SndVoice_SetPaused(SndVoice *voice, s32 paused) {
    if (voice == 0 || paused == voice->paused) {
        return;
    }
    SND_PauseSeq(voice->track, paused);
    voice->paused = paused;
}

// SndVoicePool_Acquire: takes a free heap of a player, links it to the voice and returns its record (cleared). Returns 0
// when the player has no free heap.
extern "C" SndRecord *SndVoicePool_Acquire(s32 playerIndex, SndVoice *voice);
SndRecord *SndVoicePool_Acquire(s32 playerIndex, SndVoice *voice) {
    SndPlayer *player;
    SndPlayerHeap *heap;

    player = &sndPlayerTable[playerIndex];
    heap = (SndPlayerHeap *)NNS_FndGetNextListObject(&player->heapList, 0);
    if (heap == 0) {
        return 0;
    }
    NNS_FndRemoveListObject(&player->heapList, heap);
    heap->voice = voice;
    voice->heap = heap;
    NNS_SndHeapClear(heap->record);
    return heap->record;
}

// SndVoice_Reset: clears the voice's flags and tag, then sets its fader to full volume.
void SndVoice_Reset(SndVoice *voice) {
    voice->paused = 0;
    voice->finished = 0;
    voice->startPending = 0;
    voice->unk_34 = 0;
    voice->volume = 0;
    voice->initialVolume = 0x7f;
    voice->externalVolume = 0x7f;
    SndFader_Init(&voice->fader);
    SndFader_Set(&voice->fader, 0x7f00, 1);
}

// SndVoice_InsertSorted: queues a voice into a list before the first node of a lower priority (the node's priority
// is compared with the voice's), then links the voice to the list.
void SndVoice_InsertSorted(SndList *list, SndVoice *voice) {
    u8 *node;

    node = NNS_FndGetNextListObject(list, 0);
    while (node != 0) {
        if (voice->priority < ((SndVoice *)node)->priority) {
            break;
        }
        node = NNS_FndGetNextListObject(list, node);
    }
    NNS_FndInsertListObject(list, node, voice);
    voice->player = (SndPlayer *)list;
}

// SndVoice_InsertGlobal: the same sorted insert into the global voice list.
void SndVoice_InsertGlobal(SndVoice *voice) {
    u8 *node;

    node = NNS_FndGetNextListObject(&sndVoiceActiveList, 0);
    while (node != 0) {
        if (voice->priority < ((SndVoice *)node)->priority) {
            break;
        }
        node = NNS_FndGetNextListObject(&sndVoiceActiveList, node);
    }
    NNS_FndInsertListObject(&sndVoiceActiveList, node, voice);
}

// SndVoice_Stop: lowers the volume of a voice in state 2, stops its sequence and releases it.
void SndVoice_Stop(SndVoice *voice) {
    if (voice->state == 2) {
        SND_SetPlayerVolume(voice->track, -723);
    }
    SND_StopSeq(voice->track);
    SndVoice_Release(voice);
}

// SndVoice_Allocate: takes a voice for the given priority. It comes from the free list, or else the first voice of
// the global list is stopped when its priority is not above the new one. The voice then goes into the global list.
SndVoice *SndVoice_Allocate(s32 priority) {
    SndVoice *node;

    node = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceFreeList, 0);
    if (node == 0) {
        node = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceActiveList, 0);
        if (priority < node->priority) {
            return 0;
        }
        SndVoice_Stop(node);
    }
    NNS_FndRemoveListObject(&sndVoiceFreeList, node);
    node->priority = priority;
    SndVoice_InsertGlobal(node);
    return node;
}

// SndVoice_Release: unlinks the voice from its list and the global list, clears the reference to it and returns it to
// the free list. The voice's heap goes back to its player.
extern "C" void SndVoice_Release(SndVoice *voice);
void SndVoice_Release(SndVoice *voice) {
    SndPlayer *player;
    SndPlayerHeap *heap;

    if (voice->ref != 0) {
        voice->ref->voice = 0;
        voice->ref = 0;
    }
    player = voice->player;
    NNS_FndRemoveListObject(&player->voiceList, voice);
    heap = voice->heap;
    voice->player = 0;
    if (heap != 0) {
        NNS_FndAppendListObject(&player->heapList, (u8 *)heap);
        voice->heap->voice = 0;
        voice->heap = 0;
    }
    NNS_FndRemoveListObject(&sndVoiceActiveList, voice);
    NNS_FndAppendListObject(&sndVoiceFreeList, (u8 *)voice);
    voice->state = 0;
}

// SndVoicePool_DisposeHeap (provisional name): dispose callback of a player heap. Frees its record and takes the heap
// away from the voice that uses it or out of the player's list.
void SndVoicePool_DisposeHeap(SndPlayerHeap *heap) {
    if (heap->record == 0) {
        return;
    }
    NNS_SndHeapDestroy(heap->record);
    if (heap->voice != 0) {
        heap->voice->heap = 0;
        return;
    }
    NNS_FndRemoveListObject(&sndPlayerTable[heap->playerIndex].heapList, heap);
}

// SndVoice_SetPriority: takes the voice out of its own list and the global list, stores the priority, then puts it
// back into the sorted lists.
extern "C" void SndVoice_SetPriority(SndVoice *voice, u8 priority);
void SndVoice_SetPriority(SndVoice *voice, u8 priority) {
    SndPlayer *player;

    player = voice->player;
    if (player != 0) {
        NNS_FndRemoveListObject(&player->voiceList, voice);
        voice->player = 0;
    }
    NNS_FndRemoveListObject(&sndVoiceActiveList, voice);
    voice->priority = priority;
    if (player != 0) {
        SndVoice_InsertSorted(&player->voiceList, voice);
    }
    SndVoice_InsertGlobal(voice);
}

// SndEntry_ReleaseChannels: unlocks the hardware channels of a stream entry.
void SndEntry_ReleaseChannels(SndEntry *entry) {
    if (entry->channelMask != 0) {
        SndChannel_Unlock(entry->channelMask);
        entry->channelMask = 0;
        entry->channelCount = 0;
    }
}

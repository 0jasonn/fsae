#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndvoice.h"
#include "engine/sound/sndtable_api.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndslot.h"
#include "engine/sound/sndlink.h"
#include "engine/sound/snd_seq.h"
#include "sdk/snd/snd_work.h"
#include "engine/sound/sndentry.h"

// The sequence player of the sound library (NNS_SndPlayer, NNS_SndHandle): 32 players in sndPlayerTable (0x24 bytes:
// the voice list, the heap list, the playable sequence count, the channel mask and the volume), 16 voices in
// sndVoiceTable (0x44 bytes) and the references that hold the voices.

// NNS_SndPlayerSetPlayerVolume (0x020bf7c8): sets the volume of a player.
extern "C" void NNS_SndPlayerSetPlayerVolume(s32 index, u8 value);
void NNS_SndPlayerSetPlayerVolume(s32 index, u8 value) {
    sndPlayerTable[index].volume = value;
}

// NNS_SndPlayerSetPlayableSeqCount (0x020bf7e0): sets how many sequences a player plays at the same time.
void NNS_SndPlayerSetPlayableSeqCount(s32 index, u32 value) {
    sndPlayerTable[index].playableSeqCount = (u16)value;
}

// NNS_SndPlayerSetAllocatableChannel (0x020bf800): sets the mask of the hardware channels that a player may use.
extern "C" void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 value);
void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 value) {
    sndPlayerTable[index].channelMask = value;
}

// NNS_SndPlayerCreateHeap: allocates a heap of size bytes for the player slotIndex (disposed of by SndVoicePool_DisposeHeap), makes
// the record in it and queues it in the player's heap list. Returns 1 on success, 0 otherwise.
s32 NNS_SndPlayerCreateHeap(s32 slotIndex, void *record, u32 size) {
    SndPlayerHeap *heap;
    SndRecord *newRecord;

    heap = (SndPlayerHeap *)NNS_SndHeapAlloc(record, size + 0x14, (void *)SndVoicePool_DisposeHeap, 0, 0);
    if (heap == 0) {
        return 0;
    }
    heap->voice = 0;
    heap->playerIndex = slotIndex;
    heap->record = 0;
    newRecord = (SndRecord *)NNS_SndHeapCreate(heap + 1, size);
    if (newRecord == 0) {
        return 0;
    }
    heap->record = newRecord;
    NNS_FndAppendListObject(&sndPlayerTable[slotIndex].heapList, (u8 *)heap);
    return 1;
}

extern "C" {
void SndVoice_StopWithFade(SndVoice *voice, s32 flag);
}

// NNS_SndPlayerStopSeq (0x020bf89c): stops the voice of a handle, fading it out over the given number of frames.
void NNS_SndPlayerStopSeq(void *slot, s32 arg) {
    SndVoice_StopWithFade((SndVoice *)*(void **)slot, arg);
}

// NNS_SndPlayerStopSeqAll (0x020bf8ac): stops every voice in use the same way.
extern "C" void NNS_SndPlayerStopSeqAll(s32 arg);
void NNS_SndPlayerStopSeqAll(s32 arg) {
    s32 i;
    SndVoice *voice;

    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        if (voice->state != 0) {
            SndVoice_StopWithFade(voice, arg);
        }
    }
}

// NNS_SndPlayerPause (0x020bf8ec): pauses or resumes the voice of a handle.
extern "C" void NNS_SndPlayerPause(void **slot, s32 arg);
void NNS_SndPlayerPause(void **slot, s32 arg) {
    SndVoice_SetPaused((SndVoice *)*slot, arg);
}

// Pauses or resumes every voice of a sound player.
extern "C" void SndVoicePool_SetPaused(s32 index, s32 arg) {
    u8 *node = NNS_FndGetNextListObject(&sndPlayerTable[index].voiceList, 0);
    if (!node) return;
    do {
        u8 *next = NNS_FndGetNextListObject(&sndPlayerTable[index].voiceList, node);
        SndVoice_SetPaused((SndVoice *)node, arg);
        node = next;
    } while (node);
}

// NNS_SndHandleInit (0x020bf954): makes a handle that holds no voice.
extern "C" void NNS_SndHandleInit(void * volatile *ref);
void NNS_SndHandleInit(void * volatile *ref) {
    *ref = 0;
}

// NNS_SndHandleReleaseSeq (0x020bf960): parts a handle from its voice; the voice plays on.
extern "C" void NNS_SndHandleReleaseSeq(void * volatile *ref);
void NNS_SndHandleReleaseSeq(void * volatile *ref) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->ref = NULL;
        *ref = 0;
    }
}

// NNS_SndPlayerCountPlayingSeqByPlayerNo (0x020bf97c): number of voices that play on a sound player.
extern "C" u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 index);
u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 index) {
    return sndPlayerTable[index].voiceList.count;
}

// NNS_SndPlayerSetVolume (0x020bf994): sets the external volume of the voice in the reference, when there is one.
extern "C" void NNS_SndPlayerSetVolume(void * volatile *ref, u8 value);
void NNS_SndPlayerSetVolume(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->externalVolume = value;
    }
}

// NNS_SndPlayerSetInitialVolume (0x020bf9a8): sets the initial volume of the voice in the reference, when there is one.
extern "C" void NNS_SndPlayerSetInitialVolume(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->initialVolume = value;
    }
}

// Sets the channel priority of the track of the handle's voice, when there is one.
extern "C" void NNS_SndPlayerSetChannelPriority(void * volatile *ref, u8 priority) {
    if (*ref != NULL) {
        SND_SetPlayerChannelPriority(((SndVoice *)*ref)->track, priority);
    }
}

// Sets the pan of the tracks in trackMask of the handle's voice, when there is one.
extern "C" void NNS_SndPlayerSetTrackPan(void * volatile *ref, u32 trackMask, s32 pan) {
    if (*ref != NULL) {
        SND_SetTrackPan(((SndVoice *)*ref)->track, trackMask, pan);
    }
}

// NNS_SndPlayerSetTempoRatio: sets the tempo ratio of the track of the voice the reference holds, when there is one.
extern "C" void NNS_SndPlayerSetTempoRatio(SndVoiceRef *ref, s32 tempo);
void NNS_SndPlayerSetTempoRatio(SndVoiceRef *ref, s32 tempo) {
    if (ref->voice != 0) {
        SND_SetPlayerTempoRatio(ref->voice->track, tempo);
    }
}

// NNS_SndPlayerSetSeqNo (0x020bfa1c): notes in the voice of a handle that it plays a sequence of the archive, and its
// number.
extern "C" void NNS_SndPlayerSetSeqNo(void * volatile *ref, u16 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->seqType = 1;
        ((SndVoice *)*ref)->seqNo = value;
    }
}

// NNS_SndPlayerSetSeqArcNo (0x020bfa3c): notes in the voice of a handle that it plays an entry of a sequence archive,
// with the number of the archive and of the entry.
extern "C" void NNS_SndPlayerSetSeqArcNo(void * volatile *ref, u16 value, u16 value2) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->seqType = 2;
        ((SndVoice *)*ref)->seqNo = value;
        ((SndVoice *)*ref)->seqArcIndex = value2;
    }
}

// Sets up the voice lists, the 16 voices (all free) and the 32 sound players (volume 0x7f, one sequence).
extern "C" void SndVoice_InitAll(void) {
    s32 i;
    SndVoice *voice;
    SndPlayer *player;
    s32 j;
    NNS_FndInitList(&sndVoiceActiveList, 20);
    NNS_FndInitList(&sndVoiceFreeList, 20);
    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        voice->state = 0;
        voice->track = i;
        NNS_FndAppendListObject(&sndVoiceFreeList, (u8 *)voice);
    }
    for (j = 0; j < 32; j++) {
        player = &sndPlayerTable[j];
        NNS_FndInitList(&player->voiceList, 12);
        NNS_FndInitList(&player->heapList, 0);
        player->volume = 0x7f;
        player->playableSeqCount = 1;
        player->channelMask = 0;
    }
}

// SndVoice_UpdateList: updates every voice of the global list once per frame. A voice that has finished and whose
// track is not in the player status mask is released. Other voices advance their fader, get a new volume from three
// table entries and the current fader value, and apply it when it changed. A voice in state 2 with a finished
// fader is stopped, and a pending start is applied.
extern "C" void SndVoice_UpdateList(void);
void SndVoice_UpdateList(void) {
    u32 status;
    SndVoice *voice;
    SndVoice *next;
    s32 volume;
    s32 minVolume;
    s32 levelB;
    s32 levelC;
    s32 levelA;

    status = SND_GetPlayerStatus();
    voice = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceActiveList, 0);
    if (voice == 0) {
        return;
    }
    minVolume = -0x8000;
    do {
        next = (SndVoice *)NNS_FndGetNextListObject(&sndVoiceActiveList, (u8 *)voice);
        if (voice->finished == 0) {
            if (SND_IsFinishedCommandTag(voice->commandTag) != 0) {
                voice->finished = 1;
            }
        }
        if (voice->finished != 0 && (status & (1 << voice->track)) == 0) {
            SndVoice_Release(voice);
        } else {
            SndFader_Update(&voice->fader);
            levelB = sndDecibelSquareTable[voice->externalVolume];
            levelC = sndDecibelSquareTable[voice->initialVolume];
            levelA = sndDecibelSquareTable[voice->player->volume];
            volume = sndDecibelSquareTable[SndFader_Get(&voice->fader) >> 8];
            volume += levelA + (levelC + levelB);
            if (volume < minVolume) {
                volume = minVolume;
            } else if (volume > 0x7fff) {
                volume = 0x7fff;
            }
            if (volume != voice->volume) {
                SND_SetPlayerVolume(voice->track, volume);
                voice->volume = volume;
            }
            if (voice->state == 2 && SndFader_IsFinished(&voice->fader) != 0) {
                SndVoice_Stop(voice);
            }
            if (voice->startPending != 0) {
                SND_StartPreparedSeq(voice->track);
                voice->startPending = 0;
            }
        }
        voice = next;
    } while (next != 0);
}

// SndVoicePool_Start: starts a voice on a player for a reference. The reference first releases the voice it
// holds. When the player is full, its first voice is stopped if its priority is not above the new one. The new voice is
// queued in the player and linked with the reference both ways.
extern "C" SndVoice *SndVoicePool_Start(SndVoiceRef *ref, s32 pool, s32 priority);
SndVoice *SndVoicePool_Start(SndVoiceRef *ref, s32 pool, s32 priority) {
    SndPlayer *player;
    SndVoice *voice;

    player = &sndPlayerTable[pool];
    if (ref->voice != 0) {
        NNS_SndHandleReleaseSeq((void * volatile *)ref);
    }
    if (player->voiceList.count >= player->playableSeqCount) {
        voice = (SndVoice *)NNS_FndGetNextListObject(&player->voiceList, 0);
        if (voice == 0) {
            return 0;
        }
        if (priority < voice->priority) {
            return 0;
        }
        SndVoice_Stop(voice);
    }
    voice = SndVoice_Allocate(priority);
    if (voice == 0) {
        return 0;
    }
    SndVoice_InsertSorted(&player->voiceList, voice);
    voice->ref = ref;
    ref->voice = voice;
    return voice;
}

// SndVoice_Free (0x020bfd1c, provisional name): releases a voice that could not be started (SndArc_StartSeq). The four
// arguments are only passed on because the original is a tail call.
void SndVoice_Free(s32 a, s32 b, s32 c, s32 d) {
    ((void (*)(s32, s32, s32, s32))SndVoice_Release)(a, b, c, d);
}

// Prepares a sequence on the voice's track with the player's channel mask; it starts at the next update.
extern "C" void SndVoice_PrepareSeq(SndVoice *voice, const void *data, u32 offset, const void *bank) {
    SndPlayer *player = voice->player;
    SND_PrepareSeq(voice->track, data, offset, bank);
    u32 mask = player->channelMask;
    if (mask) SND_SetTrackAllocatableChannel(voice->track, 0xffff, mask);
    SndVoice_Reset(voice);
    voice->commandTag = SND_GetCurrentCommandTag();
    voice->startPending = 1;
    voice->state = 1;
}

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
    voice->seqType = 0;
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

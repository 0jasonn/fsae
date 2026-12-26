#include "engine/functions.h"
#include "global.h"
#include "engine/sound/snd_seq.h"
#include "engine/sound/sndvoice.h"

// SndVoice_Setup: an active voice (state nonzero) with a flag gets its sub-list set up with that capacity, its
// priority cleared and its state set to 2. A zero flag stops the voice instead.
extern "C" void SndVoice_Setup(SndVoice *voice, s32 flag);
void SndVoice_Setup(SndVoice *voice, s32 flag) {
    SndVoiceFull *v = (SndVoiceFull *)voice;

    if (v == 0 || v->state == 0) {
        return;
    }
    if (flag == 0) {
        SndVoice_Stop(voice);
        return;
    }
    SndFader_Set(&v->subList, 0, flag);
    SndVoice_SetPriority(voice, 0);
    v->state = 2;
}

// SndVoice_SetPaused: pauses or resumes the voice's sequence when the flag differs from the stored one.
void SndVoice_SetPaused(SndVoice *voice, s32 paused) {
    SndVoiceFull *v = (SndVoiceFull *)voice;

    if (v == 0 || paused == v->paused) {
        return;
    }
    SND_PauseSeq(v->track, paused);
    v->paused = paused;
}

// SndVoicePool_Acquire: takes a voice from the free list of a pool group, links it to the owner and returns its
// record (cleared). Returns 0 when the free list is empty.
extern "C" SndRecord *SndVoicePool_Acquire(s32 group, SndVoiceOwner *owner);
SndRecord *SndVoicePool_Acquire(s32 group, SndVoiceOwner *owner) {
    u8 *pool;
    SndVoiceFull *node;

    pool = (u8 *)sndPlayerTable + group * 0x24;
    node = (SndVoiceFull *)LinkList_Next((SndList *)(pool + 0xc), 0);
    if (node == 0) {
        return 0;
    }
    LinkList_Remove((SndList *)(pool + 0xc), node);
    node->owner = owner;
    owner->heapEntry = (u32)node;
    SndRecord_Clear(node->record);
    return node->record;
}

// SndVoice_Reset: clears the voice's flags and tag, then sets up its sub-list.
void SndVoice_Reset(SndVoice *voice) {
    SndVoiceFull *v = (SndVoiceFull *)voice;

    v->paused = 0;
    v->finished = 0;
    v->startPending = 0;
    v->unk_34 = 0;
    v->volume = 0;
    v->initialVolume = 0x7f;
    v->externalVolume = 0x7f;
    SndFader_Init(&v->subList);
    SndFader_Set(&v->subList, (u8 *)0x7f00, 1);
}

// SndVoice_InsertSorted: queues a voice into a list before the first node of a lower priority (the node's priority
// is compared with the voice's), then links the voice to the list.
void SndVoice_InsertSorted(SndList *list, SndVoice *voice) {
    u8 *node;

    node = LinkList_Next(list, 0);
    while (node != 0) {
        if (voice->priority < ((SndVoice *)node)->priority) {
            break;
        }
        node = LinkList_Next(list, node);
    }
    SndList_InsertBefore(list, node, voice);
    voice->list = list;
}

// SndVoice_InsertGlobal: the same sorted insert into the global voice list.
void SndVoice_InsertGlobal(SndVoice *voice) {
    u8 *node;

    node = LinkList_Next(&sndVoiceActiveList, 0);
    while (node != 0) {
        if (voice->priority < ((SndVoice *)node)->priority) {
            break;
        }
        node = LinkList_Next(&sndVoiceActiveList, node);
    }
    SndList_InsertBefore(&sndVoiceActiveList, node, voice);
}

// SndVoice_Stop: lowers the volume of a voice in state 2, stops its sequence and releases it.
void SndVoice_Stop(SndVoice *voice) {
    SndVoiceFull *v = (SndVoiceFull *)voice;

    if (v->state == 2) {
        SND_SetPlayerVolume(v->track, -723);
    }
    SND_StopSeq(v->track);
    SndVoice_Release(voice);
}

// SndVoice_Allocate: takes a voice for the given priority. It comes from the free list, or else the first voice of
// the global list is stopped when its priority is not above the new one. The voice then goes into the global list.
SndVoice *SndVoice_Allocate(s32 priority) {
    SndVoiceFull *node;

    node = (SndVoiceFull *)LinkList_Next(&sndVoiceFreeList, 0);
    if (node == 0) {
        node = (SndVoiceFull *)LinkList_Next(&sndVoiceActiveList, 0);
        if (priority < node->priority) {
            return 0;
        }
        SndVoice_Stop((SndVoice *)node);
    }
    LinkList_Remove(&sndVoiceFreeList, node);
    node->priority = priority;
    SndVoice_InsertGlobal((SndVoice *)node);
    return (SndVoice *)node;
}

// SndVoice_Release: unlinks the voice from its list and the global list, clears its record's link and returns it to
// the free list. The voice's record goes back to its group's list.
extern "C" void SndVoice_Release(SndVoice *voice);
void SndVoice_Release(SndVoice *voice) {
    SndVoiceFull *v = (SndVoiceFull *)voice;
    SndList *list;
    SndRecord *record;

    if (v->link != 0) {
        *v->link = 0;
        v->link = 0;
    }
    list = v->list;
    LinkList_Remove(list, v);
    record = v->record;
    v->list = 0;
    if (record != 0) {
        SndList_Append((SndList *)((u8 *)list + 0xc), (u8 *)record);
        *(u32 *)((u8 *)v->record + 0xc) = 0;
        v->record = 0;
    }
    LinkList_Remove(&sndVoiceActiveList, v);
    SndList_Append(&sndVoiceFreeList, (u8 *)v);
    v->state = 0;
}

// SndVoicePool_DisposeHeap: frees the voice's record and takes the voice out of its table list. A voice with an owner only
// clears the owner's word at +8 instead.
// The name SndVoicePool_DisposeHeap is provisional.
void SndVoicePool_DisposeHeap(SndVoice *voice) {
    if (voice->record == 0) {
        return;
    }
    SndRecord_Free(voice->record);
    if (voice->owner != 0) {
        voice->owner->heapEntry = 0;
        return;
    }
    LinkList_Remove(sndPlayerTable + voice->index * 0x24 + 0xc, voice);
}

// SndVoice_SetPriority: takes the voice out of its own list and the global list, stores the priority, then puts it
// back into the sorted lists.
extern "C" void SndVoice_SetPriority(SndVoice *voice, u8 priority);
void SndVoice_SetPriority(SndVoice *voice, u8 priority) {
    SndList *list;

    list = voice->list;
    if (list != 0) {
        LinkList_Remove(list, voice);
        voice->list = 0;
    }
    LinkList_Remove(&sndVoiceActiveList, voice);
    voice->priority = priority;
    if (list != 0) {
        SndVoice_InsertSorted(list, voice);
    }
    SndVoice_InsertGlobal(voice);
}

// SndVoice_ReleaseChannel: unlocks the voice's channel mask and clears it.
void SndVoice_ReleaseChannel(SndVoice *voice) {
    if (voice->channelMask != 0) {
        SndChannel_Unlock(voice->channelMask);
        voice->channelMask = 0;
        voice->channelCount = 0;
    }
}

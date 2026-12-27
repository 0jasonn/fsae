#include "engine/functions.h"
#include "engine/menusound.h"
#include "ui/widget/menu_pool.h"

// SndArc_StartSeq (0x020c186c, provisional name): starts a sequence for a handle: takes a voice of the player, loads
// the bank and the sequence into its heap (the voice is released and 0 returned when that fails), prepares the sequence
// and sets its volume, channel priority and number.
s32 SndArc_StartSeq(void * volatile *ref, s32 pool, s32 id, s32 priority, MenuSoundEntry *entry, s32 index) {
    void *voice;
    void *record;
    MenuSoundData *data;
    MenuSoundData *seq;
    s32 zero;

    voice = SndVoicePool_Start(ref, pool, priority);
    if (voice == NULL) {
        return 0;
    }
    record = SndVoicePool_Acquire(pool, voice);
    zero = 0;
    if (NNSi_SndArcLoadBank(id, 6, record, zero, &seq) != 0) {
        ((void (*)(s32))SndVoice_Free)((s32)voice);
        return zero;
    }
    if (NNSi_SndArcLoadSeq(index, 1, record, zero, &data) != 0) {
        ((void (*)(s32))SndVoice_Free)((s32)voice);
        return zero;
    }
    SndVoice_PrepareSeq((SndVoice *)voice, (u8 *)data + data->dataOffset, zero, seq);
    NNS_SndPlayerSetInitialVolume(ref, entry->volume);
    NNS_SndPlayerSetChannelPriority(ref, entry->priority);
    NNS_SndPlayerSetSeqNo(ref, index);
    return 1;
}

// SndArc_StartSeqArc (0x020c1970, provisional name): the same for a sequence of a sequence archive that is already
// loaded (data).
s32 SndArc_StartSeqArc(void * volatile *ref, s32 pool, s32 id, s32 priority, MenuSoundEntry *entry, MenuSoundData *data, s32 fadeIn, s32 fadeOut) {
    void *voice;
    void *record;
    MenuSoundData *seq;
    s32 zero;

    voice = SndVoicePool_Start(ref, pool, priority);
    if (voice == NULL) {
        return 0;
    }
    record = SndVoicePool_Acquire(pool, voice);
    zero = 0;
    if (NNSi_SndArcLoadBank(id, 6, record, zero, &seq) != 0) {
        ((void (*)(s32))SndVoice_Free)((s32)voice);
        return zero;
    }
    SndVoice_PrepareSeq((SndVoice *)voice, (u8 *)data + data->dataOffset, *(s32 *)entry, seq);
    NNS_SndPlayerSetInitialVolume(ref, entry->volume);
    NNS_SndPlayerSetChannelPriority(ref, entry->priority);
    NNS_SndPlayerSetSeqArcNo(ref, fadeIn, fadeOut);
    return 1;
}

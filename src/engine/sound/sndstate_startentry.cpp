#include "engine/functions.h"
#include "engine/menusound.h"
#include "ui/widget/menu_pool.h"

// SndArc_StartSeq (0x020c186c): starts the sound of a menu sound entry for a reference. A voice is taken from the
// pool, the sequence (kind 6 lookup) and the sound data (lookup 1) are acquired for it; when one of them fails the
// voice is released and 0 is returned. On success the sequence is prepared and the entry bytes and the fade
// (index) are applied to the reference.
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

// SndArc_StartSeqArc (0x020c1970): like SndArc_StartSeq, but the sound data comes from the caller (data)
// and the entry word is the second value passed to the sequence; the fade times are set from fadeIn and fadeOut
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

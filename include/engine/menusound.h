#ifndef ENGINE_MENUSOUND_H
#define ENGINE_MENUSOUND_H

#include "engine/functions.h"
#include "engine/sound/sndvoice.h"

// How a sequence is played: an entry of the sequence table of the sound archive, or of a sequence archive (0x0c bytes there)
typedef struct MenuSoundEntry {
    s32 fileIndex;   // 0x00: file of the sequence; in a sequence archive the offset of its data, -1 for a free entry
    u16 bankIndex;   // 0x04
    u8 volume;       // 0x06: initial volume of the voice (NNS_SndPlayerSetInitialVolume)
    u8 priority;     // 0x07: channel priority (NNS_SndPlayerSetChannelPriority)
    u8 playerPriority; // 0x08: priority of the voice on its player
    u8 playerIndex;  // 0x09: entry of sndPlayerTable
    u8 unk_0a[2];
} MenuSoundEntry;

// Result record of the sound data lookups: +0x18 is the offset of the sequence data from the record
typedef struct MenuSoundData {
    u8 unk_00[0x18];
    s32 dataOffset;
} MenuSoundData;

extern "C" {
void *SndVoicePool_Start(void * volatile *ref, s32 pool, s32 priority);
void *SndVoicePool_Acquire(s32 pool, void *voice);
s32 NNSi_SndArcLoadSeq(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out);
s32 NNSi_SndArcLoadBank(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out);
s32 NNSi_SndArcLoadSeqArc(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out);
void SndVoice_PrepareSeq(SndVoice *voice, const void *data, u32 offset, const void *bank);
void NNS_SndPlayerSetChannelPriority(void * volatile *ref, u8 value);
void NNS_SndPlayerSetSeqArcNo(void * volatile *ref, s32 fadeIn, s32 fadeOut);
void NNS_SndPlayerSetSeqNo(void * volatile *ref, s32 value); // the ROM callers pass a full word (menu_api.h has u16)
}
void SndVoice_Free(s32 a, s32 b, s32 c, s32 d);

extern "C" {
s32 SndArc_StartSeq(void * volatile *ref, s32 pool, s32 id, s32 priority, MenuSoundEntry *entry, s32 index);
s32 SndArc_StartSeqArc(void * volatile *ref, s32 pool, s32 id, s32 priority, MenuSoundEntry *entry, MenuSoundData *data, s32 fadeIn, s32 fadeOut);
}


#endif

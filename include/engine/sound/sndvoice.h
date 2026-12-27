#ifndef ENGINE_SOUND_SNDVOICE_H
#define ENGINE_SOUND_SNDVOICE_H

#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndrecord.h"

struct SndVoice;
struct SndVoiceRef;

// Heap of a sound player (allocated by NNS_SndPlayerCreateHeap, the heap memory follows): a voice takes one while it plays
typedef struct SndPlayerHeap {
    /* 00 */ u8 *prev;           // links of SndPlayer::heapList
    /* 04 */ u8 *next;
    /* 08 */ SndRecord *record;  // record made in the memory after this header
    /* 0c */ struct SndVoice *voice; // the voice that uses the heap, 0 while it is free
    /* 10 */ s32 playerIndex;    // entry of sndPlayerTable it belongs to
} SndPlayerHeap;

// Sound player (0x24 bytes, 32 of them in sndPlayerTable): the voices that play on it and its free heaps
typedef struct SndPlayer {
    /* 00 */ SndList voiceList;  // sorted by priority
    /* 0c */ SndList heapList;
    /* 18 */ u32 playableSeqCount; // most voices at the same time
    /* 1c */ u32 channelMask;
    /* 20 */ u8 volume;
    /* 21 */ u8 unk_21[3];
} SndPlayer;

// Sound voice (0x44 bytes, 16 of them in sndVoiceTable): one playing sequence
typedef struct SndVoice {
    /* 00 */ struct SndVoiceRef *ref; // the reference that holds the voice, cleared by the release
    /* 04 */ SndPlayer *player;       // the player the voice is queued in
    /* 08 */ SndPlayerHeap *heap;
    /* 0c */ u8 unk_0c[0x14 - 0x0c];  // links of the player's voice list
    /* 14 */ u8 unk_14[0x1c - 0x14];  // links of the global list
    /* 1c */ SndFader fader;          // volume fade
    /* 2c */ u8 state;        // 0 = idle, 1 = started, 2 = fading out
    /* 2d */ u8 finished;     // set when the sequence reports its command tag as finished
    /* 2e */ u8 paused;
    /* 2f */ u8 startPending; // nonzero: SND_StartPreparedSeq is called on the next update
    /* 30 */ u32 commandTag;
    /* 34 */ u16 seqType;     // 1 = sequence of the sound archive, 2 = entry of a sequence archive
    /* 36 */ u16 unk_36;
    /* 38 */ u16 seqNo;       // number of the sequence, or of the sequence archive
    /* 3a */ u16 seqArcIndex; // entry of the sequence archive
    /* 3c */ u8 track;
    /* 3d */ u8 priority;
    /* 3e */ s16 volume;         // last volume set on the track
    /* 40 */ u8 initialVolume;   // index of a level table entry
    /* 41 */ u8 externalVolume;  // index of a level table entry
    /* 42 */ u8 unk_42[2];
} SndVoice;

// Reference to a sound voice: its first word is the voice (SndVoice::ref points back here).
typedef struct SndVoiceRef {
    SndVoice * volatile voice;
} SndVoiceRef;

#ifdef __cplusplus
extern "C" {
#endif
extern SndPlayer sndPlayerTable[32];
extern SndVoice sndVoiceTable[16];
extern SndList sndVoiceActiveList;
void NNS_SndHeapDestroy(SndRecord *record);
void SndChannel_Unlock(u32 mask);
void NNS_FndRemoveListObject(void *list, void *node);
void SndVoice_InsertSorted(SndList *list, SndVoice *voice);
void SndVoice_InsertGlobal(SndVoice *voice);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C"
#endif
void SndVoice_SetPaused(SndVoice *voice, s32 paused);
#ifdef __cplusplus
extern "C"
#endif
void SndVoicePool_DisposeHeap(SndPlayerHeap *heap);
#ifdef __cplusplus
extern "C"
#endif
void SndVoice_SetPriority(SndVoice *voice, u8 priority);

#endif

#ifndef ENGINE_SOUND_SNDTRACK_H
#define ENGINE_SOUND_SNDTRACK_H

#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndentry.h"

// Sound track (0x17c bytes, four of them in sndTrackTable; provisional name): plays a stream. flags: bit 0 = active,
// bit 1 = started, bit 2 = start pending, bit 3 = fading out.
typedef struct SndTrack {
    /* 00 */ SndEntry entry;
    /* 64 */ u8 unk_64[0xf0 - 0x64];
    /* f0 */ SndFader fader;
    /* 100 */ u8 unk_100[0x118 - 0x100];
    /* 118 */ u32 flags;
    /* 11c */ s32 seq;          // zero: nothing to play
    /* 120 */ s32 startData;    // nonzero: ready to start
    /* 124 */ u8 unk_124[0x128 - 0x124];
    /* 128 */ s32 counter;
    /* 12c */ u8 unk_12c[0x154 - 0x12c];
    /* 154 */ u32 *handle;
    /* 158 */ s32 priority;     // cleared when the track fades out
    /* 15c */ s32 levelIndexA;  // index into the level table sndDecibelSquareTable
    /* 160 */ s32 levelIndexB;
    /* 164 */ s32 lastVolume;
    /* 168 */ u8 unk_168[0x170 - 0x168];
    /* 170 */ void *stopCallback;
    /* 174 */ u8 unk_174[0x178 - 0x174];
    /* 178 */ void *updateCallback;
} SndTrack;

extern "C" {
extern SndTrack sndTrackTable[4];
extern SndList sndTrackCommandList;
extern u32 sndTrackThreadState[];
void SndTrack_Finish(SndTrack *track, s32 unused);
void SndTrack_RemoveCommands(SndList *list, s32 key);
void SndTrack_ReleaseCounted(SndTrack *track);
void SndTrack_Reset(SndTrack *track);
}

extern "C" void SndTrack_StopAll(s32 count);
extern "C" void SndTrack_FadeOut(SndTrack *track, s32 count);
extern "C" void SndTrack_Reset(SndTrack *track);
extern "C" void SndTrack_Stop(SndTrack *track);
extern "C" void SndTrack_Finish(SndTrack *track, s32 unused);

#endif

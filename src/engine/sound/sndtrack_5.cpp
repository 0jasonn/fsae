#include "engine/functions.h"
#include "engine/sndtrack.h"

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

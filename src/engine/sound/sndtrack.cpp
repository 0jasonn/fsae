#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndtrack.h"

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

#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndtrack.h"

// SndTrack_Stop: for an active track, releases its counter, calls its stop callback, removes its pending nodes from the
// two track lists (the second one at the list of sndTrackThreadState + 0x10e0 when that is set) and resets it.
void SndTrack_Stop(SndTrack *track) {
    if (((s32)(track->flags << 31) >> 31) == 0) {
        return;
    }
    SndTrack_ReleaseCounted(track);
    ((void (*)(SndTrack *))track->stopCallback)(track);
    SndTrack_RemoveCommands(&sndTrackCommandList, (s32)track);
    if (sndTrackThreadState[1] != 0) {
        SndTrack_RemoveCommands((SndList *)(sndTrackThreadState[1] + 0x10e0), (s32)track);
    }
    SndTrack_Reset(track);
}

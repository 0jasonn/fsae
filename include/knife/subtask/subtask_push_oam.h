#ifndef KNIFE_SUBTASK_SUBTASK_PUSH_OAM_H
#define KNIFE_SUBTASK_SUBTASK_PUSH_OAM_H

#include "engine/oam_ring.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_work.h"

// Queues the count sprites that were just drawn into the work block and counts them
static inline void PushOam(SubtaskStatusWork *&work, s32 count) {
    OamRing_Push((OamRing *)&screenResources, (const OamRecord *)work->oam, (u16)count);
    work->oamCount += count;
}

#endif

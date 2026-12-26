#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"

// Subtask OAM helper, 0x0209ad08 (subtask_dispReset at 0x0209aa2c is parked in scratch/agentA/nonmatching).


// subtask_dma_oam() (0x0209ad08): updates the OAM manager and clears the counter at +0x460 of the object in screenFlags + 0x10c.
void subtask_dma_oam(void) {
    OamRing_Flush((OamRing *)&screenResources);
    OamRing_Clear((OamRing *)&screenResources);
    *(u32 *)(*(u8 **)(((u8 *)&screenFlags) + 0x10c) + 0x460) = 0;
}

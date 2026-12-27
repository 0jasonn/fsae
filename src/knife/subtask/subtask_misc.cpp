#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_work.h"

// Subtask OAM helper, 0x0209ad08 (subtask_dispReset at 0x0209aa2c is parked in scratch/agentA/nonmatching).


// subtask_dma_oam() (0x0209ad08): updates the OAM manager and clears the number of OAM entries of the work block.
void subtask_dma_oam(void) {
    OamRing_Flush((OamRing *)&screenResources);
    OamRing_Clear((OamRing *)&screenResources);
    screenFlags.work->oamCount = 0;
}

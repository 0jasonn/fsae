#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm.h"
#include "engine/task_state.h"

// Functions in this file (module com, original names from the debug build): CommInfoTask (CommInfoTask())

extern void (*const infoTaskTable[])(void); // info task table, indexed by taskStep

// CommInfoTask (0x02028b34): calls the info task for taskStep.
void CommInfoTask(void) {
    infoTaskTable[taskStep]();
}

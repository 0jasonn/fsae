#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm.h"
#include "engine/data_0212c500.h"

// Functions in this file (module com, original names from the debug build): CommInfoTask (CommInfoTask())

extern void (*const data_020f25a8[])(void); // info task table, indexed by taskStep

// CommInfoTask (0x02028b34): calls the info task for taskStep.
void CommInfoTask(void) {
    data_020f25a8[taskStep]();
}

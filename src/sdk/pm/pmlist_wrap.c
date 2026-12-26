#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"

// Removes an item from one of the two power management lists. The item arrives in r0 and goes to r1 for
// PMi_DeleteList, with the list head as r0.

void PM_DeletePreSleepCallback(void *item) {
    PMi_DeleteList(&PMi_PreSleepCallbackList, item);
}

void PM_DeletePostSleepCallback(void *item) {
    PMi_DeleteList(&PMi_PostSleepCallbackList, item);
}

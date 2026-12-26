#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"
#include "sdk/wm/wm_system.h"
#include "sdk/wm/wm_sleep.h"

// WMi_RegisterSleepCallback() (0x0201f348): registers the WM sleep callback record with the PM post-exit hook list.
void WMi_RegisterSleepCallback(void) {
    wmState.sleepCallback = WmSleepCallback;
    wmState.sleepCallbackArg = 0;
    PM_InsertPreSleepCallback(&wmState.sleepCallback, 1000);
}

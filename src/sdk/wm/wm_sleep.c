#include "sdk/wm/wm_sleep.h"
#include "sdk/pm/pm.h"
#include "sdk/wm/wm_system.h"
#include "sdk/os/os_terminate.h"

// Provisional name. Remove the callback record used by WMi_RegisterSleepCallback.
void WMi_UnregisterSleepCallback(void) {
    PM_DeletePreSleepCallback(&wmState.sleepCallback);
}

// Provisional name. The registered callback terminates the program.
void WmSleepCallback(void) {
    OS_Terminate();
}

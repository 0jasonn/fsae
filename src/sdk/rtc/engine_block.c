#include "global.h"
#include "types.h"
#include "sdk/rtc/rtc.h"

// RTCi_GetSysWork() (0x0201a468): returns the RTC work proper, which starts at the lock word (+4) of the library state
// (dsd: rtcWorkLock).
s32 *RTCi_GetSysWork(void) {
    return &rtcWork.busy;
}

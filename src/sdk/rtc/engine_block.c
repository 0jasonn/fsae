#include "global.h"
#include "types.h"
#include "sdk/rtc/rtc.h"

// Returns the RTC work area proper, which starts at the lock word (+4) of the library state.
s32 *RTCi_GetSysWork(void) {
    return &rtcWork.busy;
}

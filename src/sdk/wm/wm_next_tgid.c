#include "global.h"
#include "types.h"
#include "sdk/rtc/rtc.h"
#include "sdk/wm/wm_system.h"

static u32 wmNextTgid = 0x10000; // next TGID, counts up; 0x10000: not seeded yet

// WM_GetNextTgid() (0x0201f7c8): returns a fresh TGID. The first call seeds the counter from the RTC time (day-of-week
// style words 1 and 2 of the time block), later calls just increment it.
u16 WM_GetNextTgid(void) {
    u32 time[3];

    if (wmNextTgid == 0x10000) {
        RTC_Init();
        if (RTC_GetTime(time) == 0) {
            wmNextTgid = (u16)(time[2] + (time[1] << 8));
        }
    }
    wmNextTgid = (u16)(wmNextTgid + 1);
    return wmNextTgid;
}

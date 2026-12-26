#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/menu.h"
#include "sdk/tp/tp.h"

// Touch_UpdateFilter (0x020beb00): debounces the last four auto-sampled touch samples (three in a row change the
// state), keeps the last valid point, reports the calibrated position with the press and release edges and returns
// whether the pen was put down in this update
u8 Touch_UpdateFilter(TouchFilter *filter, MenuInput *result) {
    u8 oldTouching = filter->touching;
    s32 i;
    s32 index;
    s32 latest;

    latest = TP_GetLatestIndexInAuto();
    for (i = 0; i < 4; i++) {
        index = latest + i - 3;
        if (index < 0) {
            index += 9;
        }
        if (filter->samples[index].touch == 0) {
            filter->touchCount = 0;
            if (filter->releaseCount < 3) {
                filter->releaseCount++;
            }
            if (filter->releaseCount >= 3) {
                filter->touching = 0;
            }
        } else {
            filter->releaseCount = 0;
            if (filter->touchCount < 3) {
                filter->touchCount++;
            }
            if (filter->touchCount >= 3) {
                filter->touching = 1;
            }
            if (filter->touching != 0) {
                if (filter->samples[index].validity == 0) {
                    filter->lastX = filter->samples[index].x;
                    filter->lastY = filter->samples[index].y;
                }
            }
        }
    }
    result->touching = filter->touching;
    result->pressed = (oldTouching == 0 && filter->touching != 0) ? 1 : 0;
    result->released = (oldTouching != 0 && filter->touching == 0) ? 1 : 0;
    TpSample raw = { 0, 0, 1, 0 };
    TpSample point;
    raw.x = filter->lastX;
    raw.y = filter->lastY;
    TP_GetCalibratedPoint(&point, &raw);
    result->x = point.x;
    result->y = point.y;
    return result->pressed;
}

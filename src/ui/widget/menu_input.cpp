#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "types.h"
#include "sdk/tp/tp.h"

// Input of the manual viewer (ui/widget/menu.h): the keys, the touch panel auto sampling and its debounce filter.

// Menu_ReadKeys (0x020be9f0, provisional name): reads the key register and the X/Y buttons mirrored in shared memory and updates the record. Opposite directions
// pressed together are filtered out (up removes down, left removes right).
void Menu_ReadKeys(void *obj) {
    MenuKeys *record = (MenuKeys *)obj;
    u16 keys = ((*(volatile u16 *)0x04000130 | *(volatile u16 *)0x02ffffa8) ^ 0x2fff) & 0x2fff;

    keys = keys & ~((keys & 0x40) << 1) & ~((keys & 0x20) >> 1);
    record->pressed = (record->held ^ keys) & keys;
    record->released = record->held & (record->held ^ keys);
    record->held = keys;
}

// Clears the nine cells (four halfwords each) and the three bytes and two halfwords after them.
void Menu_ClearCells(TouchFilter *work) {
    s32 i;

    work->touchCount = 0;
    work->releaseCount = 0;
    work->touching = 0;
    work->lastX = 0;
    work->lastY = 0;
    for (i = 0; i < 9; i++) {
        work->samples[i].touch = 0;
        work->samples[i].validity = 0;
        work->samples[i].x = 0;
        work->samples[i].y = 0;
    }
}

// Starts the touch panel auto sampling into samples (9 entries) with the calibration of the user info, then waits for the request to finish.
void Menu_StartTouch(TpSample *samples) {
    TpCalibrateParam calibrate;

    TP_Init();
    if (TP_GetUserInfo(&calibrate) != 0) {
        TP_SetCalibrateParam(&calibrate);
    }
    TP_RequestAutoSamplingStartAsync(0, 4, samples, 9);
    TP_WaitBusy(2);
    TP_CheckError(2);
}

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
    result->pos.x = point.x;
    result->pos.y = point.y;
    return result->pressed;
}

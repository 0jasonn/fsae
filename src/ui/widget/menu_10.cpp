#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Clears the nine cells (four halfwords each) and the three bytes and two halfwords after them.
void Menu_ClearCells(MenuCellWork *work) {
    s32 i;

    work->touchedCount = 0;
    work->untouchedCount = 0;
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

#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"

// Subtask buffer setup and action dispatch, 0x0209dd44 to 0x0209de18.

extern EntityFunc subtaskActionFuncs[];
extern u32 subtaskClearScreenReady;
extern u8 subtaskClearScreen[];

// subTask_setupBuffer (0x0209dd44): clears the 2 KB buffer once, flushes it and runs the variant for mode.
void subTask_setupBuffer(u32 mode) {
    if (subtaskClearScreenReady == 0) {
        MIi_CpuClearFast(0, subtaskClearScreen, 0x800);
        subtaskClearScreenReady = 1;
    }
    DC_FlushRange(subtaskClearScreen, 0x800);
    switch (mode) {
    case 0:
        BgScr_CopyBG0(subtaskClearScreen, 0, 0x800);
        break;
    case 1:
        BgScr_CopyBG1(subtaskClearScreen, 0, 0x800);
        break;
    case 2:
        BgScr_CopyBG2(subtaskClearScreen, 0, 0x800);
        break;
    case 3:
        BgScr_CopyBG3(subtaskClearScreen, 0, 0x800);
        break;
    }
}

// subTask_dispatch (0x0209ddfc): calls the action handler selected by e->action.
void subTask_dispatch(Entity *e) {
    subtaskActionFuncs[e->action](e);
}

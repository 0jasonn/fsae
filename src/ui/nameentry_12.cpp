#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/groupselectuiview.h"

// Functions in this file (provisional name for a func_ address):
//   groupSelectUIView_clearWork groupSelectUIView_clearWork (0x020afc70)

// groupSelectUIView_clearWork (0x020afc70): resets the group select view (groupSelectUIView): view id 4, no rooms, no
// dialog and the first state
void groupSelectUIView_clearWork(void *self) {
    groupSelectUIView *view = (groupSelectUIView *)self;

    view->viewId = 4;
    view->waitFrames = 0;
    view->selectedRoom = 0;
    view->state = 0;
    view->scanFlag = 0;
    MI_CpuFill(view->slots, 0, 0x80);
    view->roomCount = 0;
    view->dialogId = -1;
}

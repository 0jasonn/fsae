#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/nameentryui.h"
#include "ui/widget/uiobject.h"
#include "ui/view_construction.h"

// nameEntryUIView::updateScreen (0x020af7ec): sets the palette of the four keyboard tabs (selected tab, current
// keyboard, shift lit) and, when mode is not 0, sends the changed rows of the screen
void nameEntryUIView_updateScreen(void *selfv, s32 mode) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 on = 1;
    BGInfo *info = &nameEntryBgInfo;
    s32 height = 2;
    u16 on2 = on;
    u16 off = height;
    u32 i;

    for (i = 0; i < 4; i++) {
        u16 palette = off;
        if (self->group - 1 == i || self->charSet == i) {
            palette = on;
        }
        if (i == 2 && self->redrawTimer != 0) {
            palette = on2;
        }
        set_bg_pal_xywh((u8 *)info->scrChunk->rawData, nameEntryTabPos[i].x / 8, nameEntryTabPos[i].y / 8, 5, height, palette);
    }
    if (mode != 0) {
        u16 *buffer = (u16 *)info->scrChunk->rawData;
        subTaskSendScr(1, buffer + 0x240, 0x480, 0x80);
    }
}

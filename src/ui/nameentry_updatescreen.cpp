#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/nameentryui.h"
#include "ui/widget/uiobject.h"

// nameEntryUIView::updateScreen (0x020af7ec): sets the palette of the four keyboard tabs (selected tab, current
// keyboard, shift lit) and, when mode is not 0, sends the changed rows of the screen
void nameEntryUIView_updateScreen(void *self, s32 mode) {
    u8 *obj = (u8 *)self;
    u16 on = 1;
    u8 *work = nameEntryBgInfo;
    s32 height = 2;
    u16 on2 = on;
    u16 off = height;
    u32 i;

    for (i = 0; i < 4; i++) {
        u16 palette = off;
        if ((s8)obj[0x46] - 1 == i || (s8)obj[0x47] == i) {
            palette = on;
        }
        if (i == 2 && (s8)obj[0x48] != 0) {
            palette = on2;
        }
        set_bg_pal_xywh(*(u8 **)(work + 0x14) + 0xc, nameEntryTabPos[i].x / 8, nameEntryTabPos[i].y / 8, 5, height, palette);
    }
    if (mode != 0) {
        u16 *buffer = (u16 *)(*(u8 **)(work + 0x14) + 0xc);
        subTaskSendScr(1, buffer + 0x240, 0x480, 0x80);
    }
}

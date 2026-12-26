#include "engine/functions.h"
#include "global.h"
#include "ui/nameentry_align.h"
#include "ui/nameentryui.h"
#include "ui/nameentryui_checkspace.h"
#include "ui/view_motion.h"
#include "ui/widget/uiobject.h"

// nameEntryUIView::pushAKey (0x020af1f4): enters the selected character, deletes one, or confirms the name
void nameEntryUIView_pushAKey(void *self) {
    u8 *obj = (u8 *)self;
    u16 ch;
    u32 i;

    switch ((s8)obj[0x46]) {
    case 0:
        ch = nameEntryUIView_jpMojiCheck(self, nameEntryUIView_getSelectedText(self));
        if (ch == 0) {
            SoundReq(0x40);
            return;
        }
        s32 count = (s8)obj[0x42];
        obj[0x42] = count + 1;
        *(u16 *)(obj + 0x34 + count * 2) = ch;
        if ((s8)obj[0x42] >= 6) {
            obj[0x42] = 6;
            nameEntryUIView_setRowCursor(self);
        }
        for (i = 0; i < (s8)obj[0x42]; i++) {
            nameEntryUIView_alignCenter(self, i, 0xf);
            Knife_Message_RedrawText(i, 0);
        }
        SoundReq(0x93);
        break;
    case 3:
        nameEntryUIView_backspace(self);
        break;
    case 4:
        if ((s8)obj[0x42] > 0 && nameEntryUIView_checkSpace(self)) {
            UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
            obj[0x49] = 4;
            return;
        }
        {
            s32 num = (s8)obj[0x42];
            if (num == 6) {
                obj[0x42] = num - 1;
            }
        }
        SoundReq(0x40);
        break;
    }
}

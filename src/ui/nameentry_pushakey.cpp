#include "engine/functions.h"
#include "global.h"
#include "ui/nameentry_align.h"
#include "ui/nameentryui.h"
#include "ui/nameentryui_checkspace.h"
#include "ui/view_motion.h"
#include "ui/widget/uiobject.h"
#include "ui/view_construction.h"

// nameEntryUIView::pushAKey (0x020af1f4): enters the selected character, deletes one, or confirms the name
void nameEntryUIView_pushAKey(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u16 ch;
    u32 i;

    switch (self->group) {
    case 0:
        ch = nameEntryUIView_jpMojiCheck(self, nameEntryUIView_getSelectedText(self));
        if (ch == 0) {
            SoundReq(0x40);
            return;
        }
        s32 count = self->nameLength;
        self->nameLength = count + 1;
        self->name[count] = ch;
        if (self->nameLength >= 6) {
            self->nameLength = 6;
            nameEntryUIView_setRowCursor(self);
        }
        for (i = 0; i < self->nameLength; i++) {
            nameEntryUIView_alignCenter(self, i, 0xf);
            Knife_Message_RedrawText(i, 0);
        }
        SoundReq(0x93);
        break;
    case 3:
        nameEntryUIView_backspace(self);
        break;
    case 4:
        if (self->nameLength > 0 && nameEntryUIView_checkSpace(self)) {
            UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] - 0x20) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
            self->exitState = 4;
            return;
        }
        {
            s32 num = self->nameLength;
            if (num == 6) {
                self->nameLength = num - 1;
            }
        }
        SoundReq(0x40);
        break;
    }
}

#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"
#include "ui/file_selection_buffers.h"
#include "ui/modeselui.h"
#include "ui/nameentry_align.h"
#include "ui/nameentryui.h"
#include "ui/shared_menu_state.h"
#include "ui/view_motion.h"
#include "ui/widget/baseduiview.h"
#include "ui/widget/uiobject.h"
#include "game/keyread.h"
#include "game/bg_info.h"
#include "ui/groupselectuiview.h"

void nameEntryUIView_entry_regist(void *self);

extern "C" {
void nameEntryUIView_updateCursor(void *self);
void nameEntryUIView_update(void *self);
}

// nameEntryUIView::update (0x020af548): runs the state of the name entry screen (offset 0x49): 0 load, 1 slide in,
// 2 keyboard, 3 slide out, 4 check, 5 register, 6 wait, 7 slide out and pop; then draws the list objects and sends the
// text cells
void nameEntryUIView_update(void *self) {
    u8 *obj = (u8 *)self;
    u8 **cellBufferRef;

    switch (obj[0x49]) {
    case 0:
        nameEntryUIView_loadScreen(self);
        nameEntryUIView_keybord_disp(self);
        knife_title_dialogDisp(0x839);
        obj[0x49] = 1;
        break;
    case 1:
        ((UIObject *)(data_0217f6f0 + 0x6cc))[1].durationFP = 0;
        ((UIObject *)(data_0217f6f0 + 0x6cc))[1].pos.x = (data_020de85c.x - 0x100) << 12;
        ((UIObject *)(data_0217f6f0 + 0x6cc))[1].pos.y = data_020de85c.y << 12;
        ((UIObject *)(data_0217f6f0 + 0x6cc))[2].durationFP = 0;
        ((UIObject *)(data_0217f6f0 + 0x6cc))[2].pos.x = (data_020de85c.x - 0x100) << 12;
        ((UIObject *)(data_0217f6f0 + 0x6cc))[2].pos.y = data_020de85c.y << 12;
        UIObject_movePos(&data_0217fe14, data_020de85c.x << 12, data_020de85c.y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&data_0217fe6c, data_020de85c.x << 12, data_020de85c.y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[24].durationFP = 0;
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[24].pos.x = data_020de864[0] << 12;
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[24].pos.y = (data_020de864[1] - 0x20) << 12;
        UIObject_movePos(&data_0217f36c, data_020de864[0] << 12, data_020de864[1] << 12, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].durationFP = 0;
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.x = sListPanelPos[0] << 12;
        ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.y = (sListPanelPos[1] + data_020de840) << 12;
        UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, sListPanelPos[1] << 12, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        obj[0x49] = 2;
        break;
    case 2:
        *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&data_0217fe6c) == 0x1000) {
            nameEntryUIView_updateCursor(self);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&data_0217f36c) == 0x1000) {
            basedUIView_pop_view((basedUIView *)data_0217e6f0);
            return;
        }
        break;
    case 4:
        nameEntryUIView_entryCheck(self);
        break;
    case 5:
        nameEntryUIView_entry_regist(self);
        break;
    case 6:
        if ((s8)obj[0x4e] == 0) {
            if (data_0212c510 & 1) {
                subtask_dialogDelete();
                obj[0x49] = 2;
            }
        } else {
            ((s8 *)obj)[0x4e]--;
        }
        break;
    case 7:
        if (UIObject_getDurationRatio(&data_0217f36c) == 0x1000) {
            data_021806f0[0x53d] = 0;
            basedUIView_pop_view((basedUIView *)data_0217e6f0);
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964((FileSelUIViewCtrl *)data_0217e6f0, 0x18);
    fileSelUIViewCtrl_addOamEntry_0ad964((FileSelUIViewCtrl *)data_0217e6f0, 0x17);
    cellBufferRef = &data_02180d9c.cells;
    DC_FlushRange(*cellBufferRef + 0x4800, 0x2800);
    subTaskSendBgChar(1, *cellBufferRef + 0x4800, 0x4800, 0x2800);
}

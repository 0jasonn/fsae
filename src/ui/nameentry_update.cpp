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
#include "ui/view_construction.h"

void nameEntryUIView_entry_regist(void *self);

extern "C" {
void nameEntryUIView_update(void *self);
}

// nameEntryUIView::update (0x020af548): runs the state of the name entry screen: 0 load, 1 slide in,
// 2 keyboard, 3 slide out, 4 check, 5 register, 6 wait, 7 slide out and pop; then draws the list objects and sends the
// text cells
void nameEntryUIView_update(void *selfv) {
    nameEntryUIView *self = (nameEntryUIView *)selfv;
    u8 **cellBufferRef;

    switch (self->exitState) {
    case 0:
        nameEntryUIView_loadScreen(self);
        nameEntryUIView_keybord_disp(self);
        knife_title_dialogDisp(0x839);
        self->exitState = 1;
        break;
    case 1:
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].durationFP = 0;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[1].pos.y = fileSelTitlePos.y << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].durationFP = 0;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].pos.x = (fileSelTitlePos.x - 0x100) << 12;
        ((UIObject *)(groupSelListPanelFromX + 0x6cc))[2].pos.y = fileSelTitlePos.y << 12;
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[24].durationFP = 0;
        fileSelCtrl.uiObjects[24].pos.x = sTopPanelPos[0] << 12;
        fileSelCtrl.uiObjects[24].pos.y = (sTopPanelPos[1] - 0x20) << 12;
        UIObject_movePos(&nameEntryListPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        fileSelCtrl.uiObjects[23].durationFP = 0;
        fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
        fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        self->exitState = 2;
        break;
    case 2:
        *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelTitleObjectB) == 0x1000) {
            nameEntryUIView_updateCursor(self);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&nameEntryListPanel) == 0x1000) {
            basedUIView_pop_view(&fileSelCtrl.base);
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
        if (self->messageTimer == 0) {
            if (keysPressed & 1) {
                subtask_dialogDelete();
                self->exitState = 2;
            }
        } else {
            self->messageTimer--;
        }
        break;
    case 7:
        if (UIObject_getDurationRatio(&nameEntryListPanel) == 0x1000) {
            fileSelCtrl.selectedSlot = 0;
            basedUIView_pop_view(&fileSelCtrl.base);
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x18);
    fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, 0x17);
    cellBufferRef = &fileSelBuffers.cells;
    DC_FlushRange(*cellBufferRef + 0x4800, 0x2800);
    subTaskSendBgChar(1, *cellBufferRef + 0x4800, 0x4800, 0x2800);
}

#include "engine/functions.h"
#include "global.h"
#include "knife/message/fileselui.h"
#include "knife/message/modeselui_main.h"
#include "ui/fileselui_move.h"
#include "ui/fileselui_status_api.h"
#include "ui/modeselui.h"
#include "knife/message/groupcreate.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/fileselui_view.h"
#include "ui/shared_menu_state.h"
#include "ui/view_motion.h"

#define CTRL (&fileSelCtrl)

// fileSelUIView::update() (0x020a8198): the file select screen (flag41 is the state): 0 and 1 move the objects in, 5
// waits for the move and moves the list panel, 6 checks the save status, 10 lets the player choose a file (the
// cursor is flag40), 0xf and 0x10 wait for the move out, 0x1e and 0x1f show the error of a broken file.
void fileSelUIView_update(FileSelUIView *self) {
    u32 i;
    s32 row;
    s32 slotOffset;
    s32 y;
    s32 x;
    s32 ty;
    s32 tx;
    s32 frames;
    volatile u32 *dispcnt;
    ModeSelIndexTable rows = data_020de7d0;
    UIObject *obj;
    s8 oldCursor;
    s32 curve;

    self->base.viewStack[self->base.stackIndex]->vfunc1();
    switch (self->flag41) {
    case 0:
        fileSelUIView_moveIn(self);
        self->flag41 = 5;
        knife_title_dialogDisp(0x834);
        break;
    case 1:
        fileSelUIView_moveOut(self);
        self->flag41 = 5;
        if (self->base.viewStack[self->base.stackIndex]->unk_04 != 1) {
            knife_title_dialogDisp(0x834);
        }
        break;
    case 5:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&data_0217fe14) == 0x1000) {
            UIObject_movePos(&data_0217ec8c, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            self->flag41 = 6;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&data_0217ec8c) == 0x1000) {
            self->flag41 = 10;
            if (fileSelUIView_checkSaveStatus(self) != 0) {
                self->flag41 = 0x1e;
                self->timer = 0xb4;
            }
        }
        break;
    case 10:
        if (self->base.viewStack[self->base.stackIndex]->unk_04 != 1) {
            oldCursor = (s8)self->flag40;
            switch (keysPressed) {
            case 0x80:
                self->flag43 = 1;
                self->flag40 = oldCursor + 1;
                break;
            case 0x40:
                self->flag43 = 1;
                self->flag40 = oldCursor - 1;
                break;
            case 2:
                fileSelUIView_moveOutReturn(self);
                SoundReq(0x44);
                self->flag41 = 0xf;
                break;
            case 1:
                SoundReq(0x3e);
                data_021806f0[0x53d] = self->flag40;
                multiSioSelect.index = self->flag40;
                if (fsFileCheck(self->flag40) != 0) {
                    slotOffset = (s8)self->flag40 * 0x30;
                    frames = sViewMoveFrames;
                    i = 0;
                    self->flag43 = 1;
                    UIObject_movePos(&data_0217fe14, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&data_0217fe6c, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&data_0217ec34, data_020de914[(s8)self->flag40][0] << 12,
                                     (data_020de918[(s8)self->flag40][0] - slotOffset) << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    for (i = 0; i < 3; i++) {
                        UIObject_movePos(&fileSelUIObjects[(u8)i], data_020de8fc[i].x << 12, (data_020de8fc[i].y - slotOffset) << 12, frames,
                                         ANIMATION_CURVE_EASE_OUT);
                        ty = (data_020de92c[i].y - slotOffset) << 12;
                        tx = data_020de92c[i].x << 12;
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2 + 1]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                    }
                    for (i = 0; i < 3; i++) {
                        if (i != (s8)self->flag40) {
                            fileSelUIObjects[(u8)i].unk_02[1] = 0;
                            fileSelUIObjects[rows.ids[i * 2]].unk_02[1] = 0;
                            fileSelUIObjects[rows.ids[i * 2 + 1]].unk_02[1] = 0;
                        }
                    }
                    basedUIView_push_view((basedUIView *)self, self->objB);
                } else {
                    self->flag41 = 0x10;
                    CARD_LockBackup(self);
                    UIObject_movePos(&data_0217ec8c, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                }
                break;
            }
            clamp_s8((signed char &)self->flag40, 0, 2);
            if (oldCursor != (s8)self->flag40) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = data_020de914[(s8)self->flag40][0] << 12;
            CTRL->uiObjects[3].pos.y = data_020de918[(s8)self->flag40][0] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 0xf:
        if (fileSelUIView_moveOut_wait(self)) {
            ((u8 *)&screenFlags)[0xd0] = 1;
            ((u8 *)&screenFlags)[0xd1] = 1;
            data_021806f0[0x53e] = 0x83;
            knife_title_dialogDelete();
        }
        break;
    case 0x10:
        if (fileSelUIView_moveOut_wait(self)) {
            ((u32 *)self->block4c)[self->value48++] = 1;
            basedUIView_push_view(&fileSelCtrl.base, self->objC);
        }
        break;
    case 0x1e:
        CTRL->uiObjects[53].durationFP = 0;
        CTRL->uiObjects[53].pos.x = data_020de854[0] << 12;
        CTRL->uiObjects[53].pos.y = data_020de854[1] << 12;
        if (self->timer == 0) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed & 1) {
                subtask_dialogDelete();
                subtask_dialogCreate(0xf, 0, 0, 0);
                self->timer = 0x3c;
                self->flag41 = 0x1f;
            }
        } else {
            self->timer--;
        }
        break;
    case 0x1f:
        if (self->timer == 0xf) {
            fileSelUIView_errorFileInit(self);
        }
        if (self->timer != 0) {
            self->timer--;
        } else {
            self->flag41 = 6;
            subtask_dialogDelete();
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 4);
    if (self->flag42 != 0) {
        return;
    }
    fileSelUIView_updateFileselScreen(self);
    for (row = 0; row < 3; row++) {
        if ((s8)self->flag40 == row) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2 + 1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

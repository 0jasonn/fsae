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

// fileSelUIView::update() (0x020a8198): the file select screen: 0 and 1 move the objects in, 5
// waits for the move and moves the list panel, 6 checks the save status, 10 lets the player choose a file (the
// cursor is the selected row), 0xf and 0x10 wait for the move out, 0x1e and 0x1f show the error of a broken file.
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
    ModeSelIndexTable rows = fileSelUpdateRowIds;
    UIObject *obj;
    s8 oldCursor;
    s32 curve;

    self->base.viewStack[self->base.stackIndex]->vfunc1();
    switch (self->state) {
    case 0:
        fileSelUIView_moveIn(self);
        self->state = 5;
        knife_title_dialogDisp(0x834);
        break;
    case 1:
        fileSelUIView_moveOut(self);
        self->state = 5;
        if (self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            knife_title_dialogDisp(0x834);
        }
        break;
    case 5:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelTitleObjectA) == 0x1000) {
            UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            self->state = 6;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&fileSelTopPanel) == 0x1000) {
            self->state = 10;
            if (fileSelUIView_checkSaveStatus(self) != 0) {
                self->state = 0x1e;
                self->timer = 0xb4;
            }
        }
        break;
    case 10:
        if (self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            oldCursor = (s8)self->cursor;
            switch (keysPressed) {
            case 0x80:
                self->needsRedraw = 1;
                self->cursor = oldCursor + 1;
                break;
            case 0x40:
                self->needsRedraw = 1;
                self->cursor = oldCursor - 1;
                break;
            case 2:
                fileSelUIView_moveOutReturn(self);
                SoundReq(0x44);
                self->state = 0xf;
                break;
            case 1:
                SoundReq(0x3e);
                data_021806f0[0x53d] = self->cursor;
                multiSioSelect.index = self->cursor;
                if (fsFileCheck(self->cursor) != 0) {
                    slotOffset = (s8)self->cursor * 0x30;
                    frames = sViewMoveFrames;
                    i = 0;
                    self->needsRedraw = 1;
                    UIObject_movePos(&fileSelTitleObjectA, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelTitleObjectB, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelCursorObject, fileSelCursorPosX[(s8)self->cursor][0] << 12,
                                     (fileSelCursorPosY[(s8)self->cursor][0] - slotOffset) << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    for (i = 0; i < 3; i++) {
                        UIObject_movePos(&fileSelUIObjects[(u8)i], fileSelLabelPos[i].x << 12, (fileSelLabelPos[i].y - slotOffset) << 12, frames,
                                         ANIMATION_CURVE_EASE_OUT);
                        ty = (fileSelRowPos[i].y - slotOffset) << 12;
                        tx = fileSelRowPos[i].x << 12;
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2 + 1]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                    }
                    for (i = 0; i < 3; i++) {
                        if (i != (s8)self->cursor) {
                            fileSelUIObjects[(u8)i].unk_02[1] = 0;
                            fileSelUIObjects[rows.ids[i * 2]].unk_02[1] = 0;
                            fileSelUIObjects[rows.ids[i * 2 + 1]].unk_02[1] = 0;
                        }
                    }
                    basedUIView_push_view((basedUIView *)self, self->modeSelView);
                } else {
                    self->state = 0x10;
                    CARD_LockBackup(self);
                    UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                }
                break;
            }
            clamp_s8((signed char &)self->cursor, 0, 2);
            if (oldCursor != (s8)self->cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = fileSelCursorPosX[(s8)self->cursor][0] << 12;
            CTRL->uiObjects[3].pos.y = fileSelCursorPosY[(s8)self->cursor][0] << 12;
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
            ((u32 *)self->savedStates)[self->savedStateCount++] = 1;
            basedUIView_push_view(&fileSelCtrl.base, self->nameEntryView);
        }
        break;
    case 0x1e:
        CTRL->uiObjects[53].durationFP = 0;
        CTRL->uiObjects[53].pos.x = uiWaitDialog_position[0] << 12;
        CTRL->uiObjects[53].pos.y = uiWaitDialog_position[1] << 12;
        if (self->timer == 0) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed & 1) {
                subtask_dialogDelete();
                subtask_dialogCreate(0xf, 0, 0, 0);
                self->timer = 0x3c;
                self->state = 0x1f;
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
            self->state = 6;
            subtask_dialogDelete();
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 4);
    if (self->isListHidden != 0) {
        return;
    }
    fileSelUIView_updateFileselScreen(self);
    for (row = 0; row < 3; row++) {
        if ((s8)self->cursor == row) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2 + 1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

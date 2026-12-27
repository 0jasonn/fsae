#include "engine/functions.h"
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "game/keyread.h"
#include "global.h"
#include "game/bg_info.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/modeselui.h"
#include "ui/modeselui_view.h"
#include "ui/view_motion.h"
#include "ui/fileselui_view.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui.h"

#define CTRL (&fileSelCtrl)

static inline void showObject(UIObject *obj, s32 x, s32 y) {
    obj->visible = 1;
    obj->durationFP = 0;
    obj->pos.x = x << 12;
    obj->pos.y = y << 12;
}

static inline void finishRemove(ModeSelUIView *self, s32 x, s32 y, s32 duration) {
    self->pendingMessageId = 0x835;
    UIObject_movePos(&fileSelListPanel, x, y, duration, ANIMATION_CURVE_EASE_OUT);
}

static inline void setRowVisible(u8 index, u8 visible) {
    fileSelUIObjects[index].visible = visible;
}

// modeSelUIView::updateRemove() (0x020aa4ac): the confirmation screen for removing a file (step is the state,
// cursor the cursor on yes / no, timer a frame timer)
s32 modeSelUIView_updateRemove(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelPairs pairs = modeSelRemoveYesNoIds;
    ModeSelIndexTable labels = modeSelRemoveRowIds;
    s32 next = 0;
    s8 oldCursor = self->cursor;
    u32 i;

    switch (self->step) {
    case 0:
        for (i = 0; i < 2; i++) {
            UIObject *obj = &fileSelUIObjects[pairs.pair[i][0]];
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            obj = &fileSelUIObjects[pairs.pair[i][1]];
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        }
        showObject(&CTRL->uiObjects[31], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_movePos(&modeSelRemovePanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        knife_title_dialogDisp(0x838);
        self->step = 5;
        self->cursor = 0;
        break;
    case 5:
        if (UIObject_getDurationRatio(&fileSelUIObjects[pairs.pair[0][0]]) != 0x1000) {
            break;
        }
        switch (keysPressed) {
        case 2:
            self->step = 0x14;
            break;
        case 0x20:
            self->cursor--;
            break;
        case 0x10:
            self->cursor++;
            break;
        case 1:
            if (self->cursor == 0) {
                self->step = 0x14;
            } else if (self->cursor == 1) {
                *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
                self->step = 0xf;
                self->timer = 0x3c;
                subtask_dialogCreate(7, 0, 0, 0);
                for (s32 j = 0; j < 2; j++) {
                    setRowVisible(pairs.pair[j][0], 0);
                    setRowVisible(pairs.pair[j][1], 0);
                }
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(labels.ids[k * 2], 0);
                    setRowVisible(labels.ids[k * 2 + 1], 0);
                    setRowVisible(k, 0);
                }
                CTRL->uiObjects[31].visible = 0;
                CTRL->uiObjects[23].visible = 0;
            }
            break;
        }
        clamp_s8(self->cursor, 0, 1);
        if (oldCursor != self->cursor) {
            SoundReq(0x3d);
        }
        CTRL->uiObjects[3].durationFP = 0;
        CTRL->uiObjects[3].pos.x = modeSelRemoveCursorPos[self->cursor].x << 12;
        CTRL->uiObjects[3].pos.y = modeSelRemoveCursorPos[self->cursor].y << 12;
        fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        break;
    case 0xf:
        if (self->timer == 0x1e) {
            fsDeleteFile(fileSelCtrl.selectedSlot);
        }
        if (--self->timer == 0) {
            self->timer = 2;
            self->step = 0x10;
            subtask_dialogDelete();
        }
        break;
    case 0x10:
        if (--self->timer == 0) {
            FileSelUIView *view = (FileSelUIView *)self->base.parent;

            basedUIView_pop_view(&view->base);
            view->isListHidden = 0;
            view->needsRedraw = 1;
            view->cursor = 0;
            view->base.enter();
            self->cursor = 0;
        }
        break;
    case 0x14:
        for (u32 m = 0; m < 2; m++) {
            UIObject_movePos(&fileSelUIObjects[pairs.pair[m][0]], modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[pairs.pair[m][1]], modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        UIObject_movePos(&modeSelRemovePanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        SoundReq(0x44);
        self->step = 0x19;
        break;
    case 0x19:
        if (UIObject_getDurationRatio(&fileSelUIObjects[pairs.pair[0][0]]) == 0x1000) {
            next = 1;
            finishRemove(self, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames);
        }
        break;
    }
    for (s32 n = 0; n < 2; n++) {
        if (self->cursor == n) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, pairs.pair[n][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, pairs.pair[n][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x1f);
    return next;
}

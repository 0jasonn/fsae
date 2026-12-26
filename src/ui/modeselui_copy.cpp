// modeSelUIView::updateCopy() (0x020a9e0c, size 0x6a0): the copy screen of the file select. State 0 opens the list of
// free target files, 5 moves the cursor and starts or cancels the copy, 10 copies and returns to the file view, 0xf
// waits for the closing animation.
#include "engine/functions.h"
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "game/keyread.h"
#include "global.h"
#include "game/bg_info.h"
#include "knife/subtask/subtask_dialog.h"
#include "knife/message/modeselui_main.h"
#include "ui/fileselui.h"
#include "ui/modeselui.h"
#include "ui/modeselui_view.h"
#include "ui/view_motion.h"
#include "ui/fileselui_view.h"
#include "ui/setuptext.h"
#include "ui/shared_menu_state.h"

#define CTRL (&fileSelCtrl)

static inline void setPosNow(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x;
    obj->pos.y = y;
}

static inline void setPosPoint(UIObject *obj, const ModeSelPoint *point) {
    obj->durationFP = 0;
    obj->pos.x = point->x << 12;
    obj->pos.y = point->y << 12;
}

static inline void setRowVisible(u8 index, u8 visible) {
    fileSelUIObjects[index].unk_02[1] = visible;
}

static inline void pushPosY(ModeSelUIView *self, s32 y) {
    self->savedPosY[self->savedPosYCount++] = y;
}

s32 modeSelUIView_updateCopy(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelIndexTable rows = modeSelCopyRowIds;
    s8 oldChoice = self->cursor;
    s32 i;
    s32 count;

    switch (self->step) {
    case 0:
        ((FileSelUIView *)self->base.parent)->isListHidden = 1;
        pushPosY(self, CTRL->uiObjects[55].pos.y);
        pushPosY(self, CTRL->uiObjects[56].pos.y);
        CTRL->uiObjects[30].unk_02[1] = 1;
        setPosPoint(&CTRL->uiObjects[55], &fileSelTitlePos);
        setPosPoint(&CTRL->uiObjects[56], &fileSelTitlePos);
        setPosNow(&CTRL->uiObjects[30], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12);
        UIObject_movePos(&modeSelCopyPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        self->cursor = 0;
        self->fileCount = 3 - fsFileCount();
        for (i = 0, count = 0; i < 3; i++) {
            if (fsFileCheck((u8)i) == 0) {
                self->fileSlots[count] = i;
                setPosNow(&fileSelUIObjects[rows.ids[i * 2]], fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                setPosNow(&fileSelUIObjects[rows.ids[i * 2 + 1]], fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                fileSelUIObjects[rows.ids[i * 2]].unk_02[1] = 1;
                fileSelUIObjects[rows.ids[i * 2 + 1]].unk_02[1] = 1;
                count++;
            }
        }
        self->step = 5;
        knife_title_dialogDisp(0x836);
        modeSelUIView_setupTextRender(self);
        self->needsRedraw = 1;
        break;
    case 5:
        if (UIObject_getDurationRatio(&modeSelCopyPanel) == 0x1000) {
            switch (keysPressed) {
            case 0x40:
                self->cursor--;
                break;
            case 0x80:
                self->cursor++;
                break;
            case 2:
                SoundReq(0x44);
                UIObject_movePos(&modeSelCopyPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.ids[k * 2], 0);
                    setRowVisible(rows.ids[k * 2 + 1], 0);
                }
                self->step = 0xf;
                break;
            case 1:
                self->step = 10;
                self->timer = 0x3c;
                subtask_dialogCreate(3, 0, 0, 0);
                *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
                CTRL->uiObjects[30].unk_02[1] = 0;
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.ids[k * 2], 0);
                    setRowVisible(rows.ids[k * 2 + 1], 0);
                }
                break;
            }
            clamp_s8(self->cursor, 0, self->fileCount - 1);
            if (self->cursor != oldChoice) {
                self->needsRedraw = 1;
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = fileSelCursorPosX[self->cursor][0] << 12;
            CTRL->uiObjects[3].pos.y = fileSelCursorPosY[self->cursor][0] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 10:
        CTRL->uiObjects[23].unk_02[1] = 0;
        if (self->timer == 0x1e) {
            fsCopyFile(data_021806f0[0x53d], self->fileSlots[oldChoice]);
        }
        if (--self->timer == 0) {
            // drop the two saved positions
            self->savedPosYCount--;
            self->savedPosYCount--;
            CTRL->uiObjects[23].unk_02[1] = 1;
            CTRL->uiObjects[55].durationFP = 0;
            CTRL->uiObjects[55].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[55].pos.y = fileSelTitlePos.y << 12;
            CTRL->uiObjects[56].durationFP = 0;
            CTRL->uiObjects[56].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[56].pos.y = fileSelTitlePos.y << 12;
            FileSelUIView *parent = (FileSelUIView *)self->base.parent;
            basedUIView_pop_view(&parent->base);
            parent->isListHidden = 0;
            parent->needsRedraw = 1;
            parent->cursor = 0;
            parent->base.enter();
            self->cursor = 0;
            subtask_dialogDelete();
            return 0;
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(&modeSelCopyPanel) == 0x1000) {
            UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                             sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            CTRL->uiObjects[56].pos.y = self->savedPosY[--self->savedPosYCount];
            CTRL->uiObjects[55].pos.y = self->savedPosY[--self->savedPosYCount];
            s32 y = -CTRL->uiObjects[56].pos.y >> 12;
            ((FileSelUIView *)self->base.parent)->isListHidden = 0;
            fileSelUIView_resetFileTagPos((FileSelUIView *)self->base.parent, 0, y);
            fileSelUIView_resetLinkPos((FileSelUIView *)self->base.parent, 0, y);
            ((FileSelUIView *)self->base.parent)->needsRedraw = 1;
            fileSelUIView_setupTextRender((FileSelUIView *)self->base.parent);
            modeSelUIView_moveIn(self);
            self->pendingMessageId = 0x835;
            return 2;
        }
        break;
    case 0x14:
        break;
    }
    modeSelUIView_updateCopyFileselScreen(self);
    for (s32 n = 0; n < self->fileCount; n++) {
        u8 slot = self->fileSlots[n];
        if (self->cursor == n) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[slot * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[slot * 2 + 1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x1e);
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
    return 0;
}

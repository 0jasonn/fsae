#include "engine/functions.h"
#include "ui/fileselui_view.h"
#include "global.h"
#include "knife/message/modeselui_main.h"
#include "ui/modeselui.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui_move.h"

// fileSelUIView::move (0x020a7a60) and its wrappers for the mode 0, 1 and 3 move kinds: 0x020a8138, 0x020a8148,
// 0x020a8168. The mode 2 wrapper at 0x020a8158 is matched in symbols.txt as CARD_LockBackup and is not defined here.


#define CTRL (&fileSelCtrl)

// Puts an object at a pixel position and stops its move
static inline void UIObject_setPos(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x << 12;
    obj->pos.y = y << 12;
}

// fileSelUIView::resetLinkPos (0x020a79d8): puts the first three label objects at their target positions, moved by (x, y)
void fileSelUIView_resetLinkPos(FileSelUIView *self, s32 x, s32 y) {
    UIObject_setPos(&CTRL->uiObjects[0], data_020de8fc[0].x + x, data_020de8fc[0].y + y);
    UIObject_setPos(&CTRL->uiObjects[1], data_020de8fc[1].x + x, data_020de8fc[1].y + y);
    UIObject_setPos(&CTRL->uiObjects[2], data_020de8fc[2].x + x, data_020de8fc[2].y + y);
}

// fileSelUIView::move(long) (0x020a7a60): slides the file select objects. 0 moves everything in (the title objects
// from the left, the file rows from the right), 1 moves them in again after the selected file (offset by the slot),
// 2 and 3 move them out (towards the left, respectively towards the right). The view itself is not used. The loop
// counters are separate variables: one shared counter gives other registers in case 1.
void fileSelUIView_move(void *self, s32 mode) {
    s32 frames;
    s32 slotOffset;
    s32 x;
    ModeSelIndexTable rows = data_020de7b8;

    switch (mode) {
    case 0:
        CTRL->uiObjects[4].unk_02[1] = 1;
        CTRL->uiObjects[23].unk_02[1] = 1;
        UIObject_setPos(&CTRL->uiObjects[54], data_020de85c.x, data_020de85c.y);
        UIObject_setPos(&CTRL->uiObjects[55], data_020de85c.x - 0x100, data_020de85c.y);
        UIObject_setPos(&CTRL->uiObjects[56], data_020de85c.x - 0x100, data_020de85c.y);
        UIObject_setPos(&CTRL->uiObjects[4], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[23], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_movePos(&data_0217fe14, data_020de85c.x << 12, data_020de85c.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&data_0217fe6c, data_020de85c.x << 12, data_020de85c.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            labelObj->unk_02[1] = 1;
            rowObj->unk_02[1] = 1;
            nameObj->unk_02[1] = 1;
            labelObj->durationFP = 0;
            labelObj->pos.x = (data_020de8fc[i].x + 0x100) << 12;
            labelObj->pos.y = data_020de8fc[i].y << 12;
            rowObj->durationFP = 0;
            rowObj->pos.x = (data_020de92c[i].x + 0x100) << 12;
            rowObj->pos.y = data_020de92c[i].y << 12;
            nameObj->durationFP = 0;
            nameObj->pos.x = (data_020de92c[i].x + 0x100) << 12;
            nameObj->pos.y = data_020de92c[i].y << 12;
            UIObject_movePos(labelObj, data_020de8fc[i].x << 12, data_020de8fc[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(rowObj, data_020de92c[i].x << 12, data_020de92c[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(nameObj, data_020de92c[i].x << 12, data_020de92c[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 1:
        slotOffset = data_021806f0[0x53d] * 0x30;
        x = data_020de85c.x;
        UIObject_setPos(&CTRL->uiObjects[54], x, data_020de85c.y);
        UIObject_setPos(&CTRL->uiObjects[4], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[23], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[55], data_020de85c.x + 0x100, data_020de85c.y + slotOffset);
        UIObject_setPos(&CTRL->uiObjects[56], data_020de85c.x + 0x100, data_020de85c.y + slotOffset);
        frames = sViewMoveFrames;
        UIObject_movePos(&data_0217fe14, data_020de85c.x << 12, (data_020de85c.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&data_0217fe6c, data_020de85c.x << 12, (data_020de85c.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_setPos(labelObj, data_020de8fc[i].x - 0x100, data_020de8fc[i].y - slotOffset);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            UIObject_setPos(rowObj, data_020de92c[i].x - 0x100, data_020de92c[i].y - slotOffset);
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_setPos(nameObj, data_020de92c[i].x - 0x100, data_020de92c[i].y - slotOffset);
            UIObject_movePos(labelObj, data_020de8fc[i].x << 12, (data_020de8fc[i].y - slotOffset) << 12, frames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(rowObj, data_020de92c[i].x << 12, (data_020de92c[i].y - slotOffset) << 12, frames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(nameObj, data_020de92c[i].x << 12, (data_020de92c[i].y - slotOffset) << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 2:
        frames = sViewMoveFrames;
        x = (data_020de85c.x + 0x100) << 12;
        UIObject_movePos(&data_0217fe14, x, CTRL->uiObjects[55].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&data_0217fe6c, x, CTRL->uiObjects[56].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_movePos(labelObj, (data_020de8fc[i].x - 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            x = (data_020de92c[i].x - 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *const nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    case 3:
        frames = sViewMoveFrames;
        x = (data_020de85c.x - 0x100) << 12;
        UIObject_movePos(&data_0217fe14, x, CTRL->uiObjects[55].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&data_0217fe6c, x, CTRL->uiObjects[56].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_movePos(labelObj, (data_020de8fc[i].x + 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            x = (data_020de92c[i].x + 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    }
}

// fileSelUIView::move(0) (0x020a8138)
void fileSelUIView_moveIn(void *self) {
    fileSelUIView_move(self, 0);
}

// fileSelUIView::move(1) (0x020a8148)
void fileSelUIView_moveOut(void *self) {
    fileSelUIView_move(self, 1);
}


#include "engine/functions.h"
#include "global.h"
#include "ui/modeselui_view.h"
#include "ui/modeselui.h"
#include "engine/screen_globals.h"
#include "ui/fileselui_view.h"

// Functions in this file (plain names from the debug build, C linkage):
//   modeSelUIView_viewWillApper (0x020a8ff0), modeSelUIView_leave (0x020a9048), modeSelUIView_moveIn and modeSelUIView_moveOut
//   (move(0) and move(1) wrappers, names kept because src/game/modeselui.cpp refers to them), modeSelUIView_update
//   (0x020aaaf8), modeSelUIView_vfunc2 (0x020aab7c)

// modeSelUIView::viewWillApper() (0x020a8ff0): pushes the child view when the lobby flag is set, otherwise resets the
// cursor and shows the mode select message
void modeSelUIView_viewWillApper(ModeSelUIView *self) {
    if (screenFlags.lobbyResult != 0) {
        basedUIView_push_view(&fileSelCtrl.base, self->child);
    } else {
        self->state = 1;
        self->step = 0;
        self->cursor = 0;
        self->pendingMessageId = 0;
        knife_title_dialogDisp(0x835);
    }
}

// modeSelUIView::leave() (0x020a9048): the default leave, which only removes the title dialog
void modeSelUIView_leave(ModeSelUIView *self) {
    knife_title_dialogDelete();
}

// Functions in this file (plain names from the debug build, C linkage):
//   modeSelUIView_updateApper (0x020a9054)


// modeSelUIView::updateApper() (0x020a9054): runs modeSelUIView_moveIn on the view and returns state 2
extern "C" s32 modeSelUIView_updateApper(void *self);
s32 modeSelUIView_updateApper(void *self) {
    modeSelUIView_moveIn(self);
    return 2;
}

// modeSelUIView::updateDisapper() (0x020a9064): state 0 starts the move out (move(1) and every UIObject slides to its
// off screen position), state 1 waits until the move is over, flags the objects, pops the view and shows the next
// message. Afterwards the oam entries of the three buttons are refreshed.
s32 modeSelUIView_updateDisapper(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelIndexTable oamIds = modeSelLeaveButtonIds;
    ModeSelIndexTable labelIds = modeSelLeaveRowIds;
    u8 *labels;
    FileSelUIViewCtrl *ctrl;
    u32 i;
    s32 j;

    labels = labelIds.ids;
    switch (self->step) {
    case 0:
        modeSelUIView_moveOut(self);
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (i = 0; i < 3; i++) {
            UIObject_movePos(&fileSelUIObjects[(u8)i], fileSelLabelPos[i].x << 12, fileSelLabelPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[labels[i * 2]], fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[labels[i * 2 + 1]], fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        self->step++;
        break;
    case 1:
        if (UIObject_getDurationRatio(&modeSelButtonObject) == 0x1000) {
            for (i = 0; i < 3; i++) {
                fileSelUIObjects[(u8)i].visible = 1;
                fileSelUIObjects[labels[i * 2]].visible = 1;
                fileSelUIObjects[labels[i * 2 + 1]].visible = 1;
            }
            ((FileSelUIView *)self->base.parent)->needsRedraw = 1;
            basedUIView_pop_view(self->base.parent);
            knife_title_dialogDisp(0x834);
        }
        break;
    }
    ctrl = &fileSelCtrl;
    for (j = 0; j < 3; j++) {
        if ((s8)self->cursor == j) {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, oamIds.ids[j * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, oamIds.ids[j * 2 + 1]);
        }
    }
    return 0;
}

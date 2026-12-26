#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/fileselui.h"
#include "ui/view_motion.h"
#include "ui/groupselectuiview.h"

#define CTRL (&fileSelCtrl)

// groupSelectUIView::move_in (0x020afcbc)
void groupSelectUIView::move_in(void) {
    CTRL->uiObjects[34].durationFP = 0;
    CTRL->uiObjects[34].pos.x = sTopPanelPos[0] << 12;
    CTRL->uiObjects[34].pos.y = (sTopPanelPos[1] + sTopPanelHiddenY) << 12;
    CTRL->uiObjects[23].durationFP = 0;
    CTRL->uiObjects[23].pos.x = sListPanelPos[0] << 12;
    CTRL->uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos((UIObject *)groupSelListPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames,
                     ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames,
                     ANIMATION_CURVE_EASE_OUT);
}

// groupSelectUIView::move_out (0x020afd84)
void groupSelectUIView::move_out(void) {
    s32 duration = sPanelLeaveFrames;
    UIObject_movePos((UIObject *)groupSelListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveOutRoom();
    moveFrames = sViewLeaveFrames;
}

// groupSelectUIView::move_return (0x020afe3c)
void groupSelectUIView::move_return(void) {
    s32 duration = sPanelLeaveFrames;
    UIObject_movePos((UIObject *)groupSelListPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveReturnRoom();
    moveFrames = sViewLeaveFrames;
}

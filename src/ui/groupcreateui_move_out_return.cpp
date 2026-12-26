#include "engine/functions.h"
#include "knife/message/groupcreateui_move.h"
#include "ui/groupcreateui.h"

// groupCreateUIView::move(3) (0x020ab968): slides the list objects out to the right
void groupCreateUIView_move_out_return(GroupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&groupCreate_row0Object0, (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row0Object1, (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object0, (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object1, (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

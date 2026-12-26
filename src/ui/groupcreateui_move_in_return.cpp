#include "engine/functions.h"
#include "knife/message/groupcreateui_move.h"
#include "ui/groupcreateui.h"

// groupCreateUIView::move(2): places the list objects left of the screen and slides them in (0x020ab81c)
void groupCreateUIView_move_in_return(GroupCreateUIView *self) {
    fileSelCtrl.uiObjects[26].durationFP = 0;
    fileSelCtrl.uiObjects[26].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[26].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[27].durationFP = 0;
    fileSelCtrl.uiObjects[27].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[27].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[28].durationFP = 0;
    fileSelCtrl.uiObjects[28].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[28].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[29].durationFP = 0;
    fileSelCtrl.uiObjects[29].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[29].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&groupCreate_row0Object0, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row0Object1, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object0, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object1, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

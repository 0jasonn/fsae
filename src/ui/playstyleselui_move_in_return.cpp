#include "engine/functions.h"
#include "knife/message/playstyleselui_move.h"

// playStyleSelUIView::move(2): places the list objects left of the screen and slides them in (0x020aaf4c)
void playStyleSelUIView_move_in_return(PlayStyleSelUIView *self) {
    fileSelCtrl.uiObjects[19].durationFP = 0;
    fileSelCtrl.uiObjects[19].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[19].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[20].durationFP = 0;
    fileSelCtrl.uiObjects[20].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[20].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[21].durationFP = 0;
    fileSelCtrl.uiObjects[21].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[21].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[22].durationFP = 0;
    fileSelCtrl.uiObjects[22].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[22].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&playStyleSel_row0Object0, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row0Object1, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object0, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object1, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

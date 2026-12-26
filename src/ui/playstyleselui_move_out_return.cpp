#include "engine/functions.h"
#include "knife/message/playstyleselui_move.h"

// playStyleSelUIView::move(3) (0x020ab098): slides the list objects out to the right
void playStyleSelUIView_move_out_return(PlayStyleSelUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&playStyleSel_row0Object0, (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row0Object1, (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object0, (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object1, (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

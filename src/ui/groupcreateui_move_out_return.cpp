#include "engine/functions.h"
#include "knife/message/groupcreateui_move.h"
#include "ui/groupcreateui.h"

// groupCreateUIView::move(3) (0x020ab968): slides the list objects out to the right
void groupCreateUIView_move_out_return(GroupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&data_0217f41c, (data_020de89c[0].x + 0x100) << 12, data_020de89c[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&data_0217f474, (data_020de89c[0].x + 0x100) << 12, data_020de89c[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&data_0217f4cc, (data_020de89c[1].x + 0x100) << 12, data_020de89c[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&data_0217f524, (data_020de89c[1].x + 0x100) << 12, data_020de89c[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

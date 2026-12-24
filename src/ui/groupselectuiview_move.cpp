#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/fileselui.h"
#include "ui/view_motion.h"
#include "ui/groupselectuiview.h"

#define CTRL ((FileSelUIViewCtrl *)data_0217e6f0)

// groupSelectUIView::move_in (0x020afcbc)
void groupSelectUIView::move_in(void) {
    CTRL->uiObjects[34].durationFP = 0;
    CTRL->uiObjects[34].pos.x = data_020de864[0] << 12;
    CTRL->uiObjects[34].pos.y = (data_020de864[1] + data_020de834) << 12;
    CTRL->uiObjects[23].durationFP = 0;
    CTRL->uiObjects[23].pos.x = sListPanelPos[0] << 12;
    CTRL->uiObjects[23].pos.y = (sListPanelPos[1] + data_020de840) << 12;
    UIObject_movePos((UIObject *)data_0217f6dc, data_020de864[0] << 12, data_020de864[1] << 12, data_020de83c,
                     ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, sListPanelPos[1] << 12, data_020de83c,
                     ANIMATION_CURVE_EASE_OUT);
}

// groupSelectUIView::move_out (0x020afd84)
void groupSelectUIView::move_out(void) {
    s32 duration = data_020de844;
    UIObject_movePos((UIObject *)data_0217f6dc, data_020de864[0] << 12, (data_020de864[1] + data_020de834) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, (sListPanelPos[1] + data_020de840) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveOutRoom();
    moveFrames = data_020de848;
}

// groupSelectUIView::move_return (0x020afe3c)
void groupSelectUIView::move_return(void) {
    s32 duration = data_020de844;
    UIObject_movePos((UIObject *)data_0217f6dc, data_020de864[0] << 12, (data_020de864[1] + data_020de834) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, (sListPanelPos[1] + data_020de840) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveReturnRoom();
    moveFrames = data_020de848;
}

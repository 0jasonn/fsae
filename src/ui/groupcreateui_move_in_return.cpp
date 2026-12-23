#include "engine/functions.h"
#include "knife/message/groupcreateui_move.h"
#include "ui/groupcreateui.h"

// groupCreateUIView::move(2): places the list objects left of the screen and slides them in (0x020ab81c)
void groupCreateUIView_move_in_return(GroupCreateUIView *self) {
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[26].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[26].pos.x = (data_020de89c[0].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[26].pos.y = data_020de89c[0].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[27].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[27].pos.x = (data_020de89c[0].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[27].pos.y = data_020de89c[0].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[28].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[28].pos.x = (data_020de89c[1].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[28].pos.y = data_020de89c[1].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[29].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[29].pos.x = (data_020de89c[1].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[29].pos.y = data_020de89c[1].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.x = sListPanelPos[0] << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.y = (sListPanelPos[1] + data_020de840) << 12;
    UIObject_movePos(&data_0217f41c, data_020de89c[0].x << 12, data_020de89c[0].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f474, data_020de89c[0].x << 12, data_020de89c[0].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f4cc, data_020de89c[1].x << 12, data_020de89c[1].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f524, data_020de89c[1].x << 12, data_020de89c[1].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, sListPanelPos[1] << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
}

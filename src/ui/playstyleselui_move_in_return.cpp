#include "engine/functions.h"
#include "knife/message/playstyleselui_move.h"

// playStyleSelUIView::move(2): places the list objects left of the screen and slides them in (0x020aaf4c)
void playStyleSelUIView_move_in_return(PlayStyleSelUIView *self) {
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[19].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[19].pos.x = (data_020de87c[0].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[19].pos.y = data_020de87c[0].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[20].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[20].pos.x = (data_020de87c[0].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[20].pos.y = data_020de87c[0].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[21].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[21].pos.x = (data_020de87c[1].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[21].pos.y = data_020de87c[1].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[22].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[22].pos.x = (data_020de87c[1].x - 0x100) << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[22].pos.y = data_020de87c[1].y << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].durationFP = 0;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.x = sListPanelPos[0] << 12;
    ((FileSelUIViewCtrl *)data_0217e6f0)->uiObjects[23].pos.y = (sListPanelPos[1] + data_020de840) << 12;
    UIObject_movePos(&data_0217f1b4, data_020de87c[0].x << 12, data_020de87c[0].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f20c, data_020de87c[0].x << 12, data_020de87c[0].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f264, data_020de87c[1].x << 12, data_020de87c[1].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f2bc, data_020de87c[1].x << 12, data_020de87c[1].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, sListPanelPos[1] << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
}

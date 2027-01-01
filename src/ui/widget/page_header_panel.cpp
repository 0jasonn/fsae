#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/message/wstr_format.h"
#include "ui/widget/ctrl_draw.h"
#include "ui/widget/menu.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/ui_element.h"

// PageHeaderPanel of the manual viewer's widget library (ui/widget/ui_element.h): the heading of the manual.

PageHeaderPanel::PageHeaderPanel() : text(NULL) {}

// PageHeaderPanel_setup(self, owner, value) (0x020bbba0, provisional name): sets the geometry of self through
// UIStatic_setup with the position (0x80, 9), the size (0x100, 0x12) and the value of ResPlayerPool_add (owner, 0);
// stores value at +0x1c
void PageHeaderPanel_setup(PageHeaderPanel *self, void *owner, s32 value) {
    s16 pos[2];
    s16 size[2];
    s32 geomValue;

    size[0] = 0x100;
    size[1] = 0x12;
    pos[0] = 0x80;
    pos[1] = 9;
    geomValue = ResPlayerPool_add(owner, 0);
    UIStatic_setup(self, pos, size, geomValue);
    self->textSources = (void *)value;
}

// PageHeaderPanel_setText (0x020bbbfc): sets the label of a row of the menu list: the number (unless it is 0xffff) is drawn in a
// 0x12 wide cell and the text of the row behind it
void PageHeaderPanel_setText(void *obj, s32 textPtr, s32 number) {
    PageHeaderPanel *self = (PageHeaderPanel *)obj;
    TclCanvas canvas;
    s16 tilePos[2];
    s16 tileSize[2];
    u16 digits[10];
    s32 x;
    const u16 *text;

    self->text = (const u16 *)textPtr;
    x = 0;
    tileSize[0] = 0x20;
    tileSize[1] = 2;
    tilePos[0] = x;
    tilePos[1] = x;
    TclCanvas_initObj(&canvas, 1, tilePos, tileSize, ((CtrlSourcePool *)self->textSources)->source, 0);
    if (number != 0xffff) {
        Wstr_Snprintf(digits, 10, (const u16 *)L"%u", number + 1);
        TextCanvas_DrawTextRect(&canvas.drawer, 0, 0, 0x12, 0x10, 1, 0x480, digits, StepOf(&canvas));
        x = 0x16;
    }
    text = self->text;
    TextCanvas_DrawText(&canvas.drawer, x, 8, 1, 0x20a, text, StepOf(&canvas));
}

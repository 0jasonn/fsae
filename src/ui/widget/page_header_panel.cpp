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

// Places the heading at the top of the screen with cell animation 0 of owner (0x020bbba0, provisional name). value is the pool
// of text sources.
void PageHeaderPanel_setup(PageHeaderPanel *self, void *owner, s32 value) {
    UIStatic_setup(self, Point(0x80, 9), Point(0x100, 0x12), ResPlayerPool_add(owner, 0));
    self->textSources = (void *)value;
}

// PageHeaderPanel_setText (0x020bbbfc): sets the label of a row of the menu list: the number (unless it is 0xffff) is drawn in a
// 0x12 wide cell and the text of the row behind it
void PageHeaderPanel_setText(void *obj, s32 textPtr, s32 number) {
    PageHeaderPanel *self = (PageHeaderPanel *)obj;
    self->text = (const u16 *)textPtr;
    s32 x = 0;
    TclCanvas canvas;
    TclCanvas_initObj(&canvas, 1, Point(0, 0), Point(0x20, 2), ((CtrlSourcePool *)self->textSources)->source, 0);
    if (number != 0xffff) {
        u16 digits[10];
        Wstr_Snprintf(digits, 10, (const u16 *)L"%u", number + 1);
        TextCanvas_DrawTextRect(&canvas.drawer, 0, 0, 0x12, 0x10, 1, 0x480, digits, StepOf(&canvas));
        x = 0x16;
    }
    const u16 *text = self->text;
    TextCanvas_DrawText(&canvas.drawer, x, 8, 1, 0x20a, text, StepOf(&canvas));
}

#include "engine/functions.h"
#include "knife/message/wstr_format.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_draw.h"
#include "ui/widget/ui_element.h"

extern const u16 ctrlRowNumberFormat[]; // L"%u" format string in .data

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
        Wstr_Snprintf(digits, 10, ctrlRowNumberFormat, number + 1);
        TextCanvas_DrawTextRect(&canvas.drawer, 0, 0, 0x12, 0x10, 1, 0x480, digits, StepOf(&canvas));
        x = 0x16;
    }
    text = self->text;
    TextCanvas_DrawText(&canvas.drawer, x, 8, 1, 0x20a, text, StepOf(&canvas));
}

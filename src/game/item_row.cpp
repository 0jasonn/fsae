#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/item_row_api.h"
#include "ui/widget/text_box_pane.h"

// Functions in this file (names given here; the ROM has no symbols for them):
//   TextBox_setOffset -> TextBox_setOffset (0x020b6cc4)

// TextBox_setOffset(self, arg, pos) (0x020b6cc4): the setOffset slot of TextBox: places the pane, then works out the size of
// the text (the widest line, and the sum of the line heights and gaps)
void TextBox_setOffset(void *selfv, s32 arg, s16 *pos) {
    TextBoxPane *self = (TextBoxPane *)selfv;
    s16 copy[2];
    s32 i;

    if (self->text == 0) {
        return;
    }
    copy[0] = pos[0];
    copy[1] = pos[1];
    Pane_setOffset(self, arg, copy);
    self->contentWidth = 0;
    self->contentHeight = 0;
    for (i = 0; i < self->lineCount; i++) {
        s16 candidate = self->lines[i].width;
        s16 current = self->contentWidth;

        self->contentWidth = (current < candidate) ? candidate : current;
        if (i > 0) {
            self->contentHeight = self->contentHeight + self->lineGap;
        }
        self->contentHeight = self->contentHeight + self->lines[i].height;
    }
}

#include "engine/functions.h"
#include "knife/message/tcl_text.h"
#include "ui/widget/tilebuf.h"
#include "engine/node.h"
#include "ui/widget/text_box_pane.h"

typedef struct TclTween {
    u8 unk_00[0x18];
} TclTween;

extern "C" {
void TextBox_initCanvas(TextBoxPane *self, TclText *run, TclTween *tween, void *ctx);
}

// TextBox_visit (0x020b6d74): draws the lines of a text block: sets up the run state, works out where the content
// starts from the block size, margins and alignment, then runs every line that is not clipped away
#pragma opt_loop_invariants off
// The name TextBox_visit is provisional.
extern "C" void TextBox_visit(TextBoxPane *self, void *ctx) {
    s16 clip[4];
    s16 pos[2];
    s16 size[2];
    TclTween tween;
    TclText run;
    s16 innerHeight;
    const u16 *end;
    s16 innerWidth;
    TextBoxLine *line;
    s16 y;
    s32 align;
    s16 x;

    if (self->text == NULL) {
        return;
    }
    TextBox_initCanvas(self, &run, &tween, ctx);
    innerHeight = self->sizeY - (self->marginTop + self->marginBottom);
    innerWidth = self->sizeX - (self->marginLeft + self->marginRight);
    y = self->ofsY + self->marginTop + ((innerHeight - self->contentHeight) * TextBox_getVerticalAlignment(self)) / 2;
    x = self->ofsX + self->marginLeft + ((innerWidth - self->contentWidth) * TextBox_getHorizontalAlignment(self)) / 2;
    align = TextBox_getAlignment(self);
    run.cursor = self->text;
    run.color = self->color;
    for (s32 i = 0; i < self->lineCount; i++) {
        line = &self->lines[i];
        end = (const u16 *)((u8 *)run.cursor + self->lines[i].length);
        size[0] = line->width;
        size[1] = self->lines[i].height;
        pos[0] = x;
        pos[1] = y;
        ClipRectToBounds((Rect *)clip, (const Point *)pos, (const Point *)size, (const Rect *)((u8 *)ctx + 8));
        if ((s16)(clip[3] - clip[1]) > 0) {
            run.penX = x + ((align * (self->contentWidth - self->lines[i].width)) >> 1);
            run.penY = y + self->lines[i].offsetY;
            run.pendingAdvance = 0;
            TclText_RunLine(&run, end, ctx);
        }
        run.cursor = end;
        y = y + (s16)(self->lineGap + self->lines[i].height);
    }
}

#pragma opt_loop_invariants reset

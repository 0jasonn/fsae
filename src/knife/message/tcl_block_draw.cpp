#include "engine/functions.h"
#include "knife/message/tcl_text.h"
#include "ui/widget/tilebuf.h"
#include "engine/node.h"

// One line of a text block: the width and height of the line, the offset of its first glyph and its length
typedef struct TclBlockLine {
    s16 width;
    s16 height;
    s16 offsetY;
    u16 length;
} TclBlockLine;

// Text block of the TCL text layer. Offsets follow the original layout.
typedef struct TclBlock {
    /* 00 */ u8 unk_00[0x10];
    /* 10 */ s16 left;
    /* 12 */ s16 top;
    /* 14 */ s16 width;
    /* 16 */ s16 height;
    /* 18 */ u8 unk_18[0x20 - 0x18];
    /* 20 */ const u16 *text;
    /* 24 */ s16 contentWidth;
    /* 26 */ s16 contentHeight;
    /* 28 */ u16 extra;
    /* 2a */ u8 unk_2a[0x2e - 0x2a];
    /* 2e */ s16 lineGap;
    /* 30 */ u8 unk_30[0x34 - 0x30];
    /* 34 */ TclBlockLine *lines;
    /* 38 */ u16 lineCount;
    /* 3a */ u8 align;
    /* 3b */ u8 unk_3b;
    /* 3c */ s16 marginLeft;
    /* 3e */ s16 marginRight;
    /* 40 */ s16 marginTop;
    /* 42 */ s16 marginBottom;
    /* 44 */ u8 lineAlign;
} TclBlock;

typedef struct TclTween {
    u8 unk_00[0x18];
} TclTween;

extern "C" {
void TextBox_initCanvas(TclBlock *self, TclText *run, TclTween *tween, void *ctx);
}

// TclBlock_DrawLines (0x020b6d74): draws the lines of a text block: sets up the run state, works out where the content
// starts from the block size, margins and alignment, then runs every line that is not clipped away
#pragma opt_loop_invariants off
// The name TclBlock_DrawLines is provisional.
extern "C" void TclBlock_DrawLines(TclBlock *self, void *ctx) {
    s16 clip[4];
    s16 pos[2];
    s16 size[2];
    TclTween tween;
    TclText run;
    s16 innerHeight;
    const u16 *end;
    s16 innerWidth;
    TclBlockLine *line;
    s16 y;
    s32 align;
    s16 x;

    if (self->text == NULL) {
        return;
    }
    TextBox_initCanvas(self, &run, &tween, ctx);
    innerHeight = self->height - (self->marginTop + self->marginBottom);
    innerWidth = self->width - (self->marginLeft + self->marginRight);
    y = self->top + self->marginTop + ((innerHeight - self->contentHeight) * TextBox_getVerticalAlignment(self)) / 2;
    x = self->left + self->marginLeft + ((innerWidth - self->contentWidth) * TextBox_getHorizontalAlignment(self)) / 2;
    align = TextBox_getAlignment(self);
    run.cursor = self->text;
    run.color = self->extra;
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

#include "engine/functions.h"
#include "types.h"
#include "engine/bmp_canvas.h"
#include "engine/level_table_api.h"
#include "engine/tcli_accessor_api.h"
#include "knife/message/tcl_text.h"
#include "ui/widget/pane.h"
#include "ui/widget/tilebuf.h"

// ntmv::m2d::TextBox, a pane with text: construction, the size of the text, drawing and the alignment.
// (Provisional function names.)

// A 'txt1' block. The layout and text chunks must stay in memory: the text box points into them.
typedef struct TextBoxSpec {
    u8 header[8];
    s16 x, y, w, h;
    u16 textIndex;
    u16 lineCount;
    s16 field14, fontSize, charSpacing, lineGap;
    u16 color;
    u8 align, flags;
    s16 marginLeft, marginRight, marginTop, marginBottom;
    u8 entries[1];
} TextBoxSpec;

extern "C" {
void TextBox_initCanvas(TextBox *self, TclText *run, NNSG2dCharCanvas *canvas, const TileBuffer *info);
s32 TextBox_getHorizontalAlignment(TextBox *self);
s32 TextBox_getVerticalAlignment(TextBox *self);
s32 TextBox_getAlignment(TextBox *self);
}

using ntmv::m2d::PaneClassInfo;

const PaneClassInfo TextBox::classInfo(&Pane::classInfo);

// Constructor (0x020b6bf8): the text comes from the text block of ctx
TextBox *TextBox_init(TextBox *self, const void *specv, const PaneCtx *ctx) {
    const TextBoxSpec *spec = (const TextBoxSpec *)specv;

    Pane_init(self, (const PaneSpec *)spec, ctx);
    *(void **)self = &_ZTVN4ntmv3m2d7TextBoxE[2];
    const u8 *block = (const u8 *)ctx->textBlock + 0xc;
    self->contentWidth = 0;
    self->contentHeight = 0;
    self->field2a = 0;
    self->fontSize = 0;
    *(u8 *)&self->flags = 0;
    self->text = (const u16 *)(block + ((const u32 *)block)[spec->textIndex]);
    self->lineCount = spec->lineCount;
    self->color = spec->color;
    self->field2a = spec->field14;
    self->lines = (TextBoxLine *)spec->entries;
    self->fontSize = spec->fontSize;
    self->align = spec->align;
    self->flags.mode = spec->flags;
    self->charSpacing = spec->charSpacing;
    self->lineGap = spec->lineGap;
    self->marginLeft = spec->marginLeft;
    self->marginRight = spec->marginRight;
    self->marginTop = spec->marginTop;
    self->marginBottom = spec->marginBottom;
    return self;
}

// Places the pane, then works out the size of the text: the widest line, and the sum of the line heights and gaps
// (0x020b6cc4).
void TextBox::setOffset(void *ctx, s16 *pos) {
    s16 copy[2];
    s32 i;

    if (text == 0) {
        return;
    }
    copy[0] = pos[0];
    copy[1] = pos[1];
    Pane::setOffset(ctx, copy);
    contentWidth = 0;
    contentHeight = 0;
    for (i = 0; i < lineCount; i++) {
        s16 candidate = lines[i].width;
        s16 current = contentWidth;

        contentWidth = (current < candidate) ? candidate : current;
        if (i > 0) {
            contentHeight = contentHeight + lineGap;
        }
        contentHeight = contentHeight + lines[i].height;
    }
}

// Draws the lines of the text: sets up the run state, works out where the content starts from the size, margins and
// alignment, then runs every line that is not clipped away (0x020b6d74).
#pragma opt_loop_invariants off
void TextBox::visit(void *ctx) {
    s16 clip[4];
    s16 pos[2];
    s16 size[2];
    NNSG2dCharCanvas canvas;
    TclText run;
    s16 innerHeight;
    const u16 *end;
    s16 innerWidth;
    TextBoxLine *line;
    s16 y;
    s32 align;
    s16 x;

    if (text == NULL) {
        return;
    }
    TextBox_initCanvas(this, &run, &canvas, (const TileBuffer *)ctx);
    innerHeight = sizeY - (marginTop + marginBottom);
    innerWidth = sizeX - (marginLeft + marginRight);
    y = ofsY + marginTop + ((innerHeight - contentHeight) * TextBox_getVerticalAlignment(this)) / 2;
    x = ofsX + marginLeft + ((innerWidth - contentWidth) * TextBox_getHorizontalAlignment(this)) / 2;
    align = TextBox_getAlignment(this);
    run.cursor = text;
    run.color = color;
    for (s32 i = 0; i < lineCount; i++) {
        line = &lines[i];
        end = (const u16 *)((u8 *)run.cursor + lines[i].length);
        size[0] = line->width;
        size[1] = lines[i].height;
        pos[0] = x;
        pos[1] = y;
        ClipRectToBounds((Rect *)clip, (const Point *)pos, (const Point *)size, &((const TileBuffer *)ctx)->bounds);
        if ((s16)(clip[3] - clip[1]) > 0) {
            run.penX = x + ((align * (contentWidth - lines[i].width)) >> 1);
            run.penY = y + lines[i].offsetY;
            run.pendingAdvance = 0;
            TclText_RunLine(&run, end, ctx);
        }
        run.cursor = end;
        y = y + (s16)(lineGap + lines[i].height);
    }
}

#pragma opt_loop_invariants reset

// Sets up the canvas on the pixels of the buffer and the run with the font of the text (0x020b6f4c).
void TextBox_initCanvas(TextBox *self, TclText *run, NNSG2dCharCanvas *canvas, const TileBuffer *info) {
    BmpCanvas_Init(canvas, info->tiles, info->width, info->height, 0x10, &info->bounds);
    void *font = DrawInfo_getFont((void *)info, self->fontSize);
    NNS_G2dTextCanvasInit(run, (u32)canvas, (u32)font, self->charSpacing, self->lineGap);
}

// The explicit branches preserve the three return blocks in the original selectors.
s32 TextBox_getHorizontalAlignment(TextBox *self) {
    u8 alignment = self->align & 0xf;

    if (alignment == 0) {
        goto zero;
    }
    if (alignment == 1) {
        goto one;
    }
    if (alignment == 2) {
        goto two;
    }
zero:
    return 0;
one:
    return 1;
two:
    return 2;
}

// Vertical alignment of the text box from the high nibble of align: 0, 1 or 2 (0 for other values).
s32 TextBox_getVerticalAlignment(TextBox *self) {
    u8 alignment = self->align >> 4;

    if (alignment == 0) {
        goto zero;
    }
    if (alignment == 1) {
        goto one;
    }
    if (alignment == 2) {
        goto two;
    }
zero:
    return 0;
one:
    return 1;
two:
    return 2;
}

// Resolves the alignment flag (0x020b7028). A zero flag selects the fallback.
s32 TextBox_getAlignment(TextBox *self) {
    u32 alignment;

    alignment = self->flags.mode;
    switch (alignment) {
    case 0:
    default:
        return TextBox_getHorizontalAlignment(self);
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    }
}

// (0x020b7074)
const PaneClassInfo *TextBox::getClassInfo() const {
    return &classInfo;
}

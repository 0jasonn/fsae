#include "types.h"
#include "ui/widget/text_box_pane.h"

// TextBox_init(self, spec, ctx) (0x020b6bf8, provisional name): constructor of TextBox. The base Pane is built from spec;
// the text comes from the text block of ctx.
void *TextBox_init(void *selfv, const void *specv, const void *ctxv) {
    TextBoxPane *self = (TextBoxPane *)selfv;
    const TextBoxSpec *spec = (const TextBoxSpec *)specv;
    const PaneCtx *ctx = (const PaneCtx *)ctxv;

    Pane_init((Pane *)self, (const PaneSpec *)spec, (void *)ctxv);
    self->vtable = textBoxVtable;
    const u8 *block = (const u8 *)ctx->textBlock + 0xc;
    self->contentWidth = 0;
    self->contentHeight = 0;
    self->field2a = 0;
    self->fontIndex = 0;
    *(u8 *)&self->flags = 0;
    self->text = (const u16 *)(block + ((const u32 *)block)[spec->textIndex]);
    self->lineCount = spec->lineCount;
    self->color = spec->color;
    self->field2a = spec->field14;
    self->lines = (TextBoxLine *)spec->entries;
    self->fontIndex = spec->fontIndex;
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

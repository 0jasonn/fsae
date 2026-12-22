#include "types.h"
#include "ui/widget/text_box_pane.h"

// TextBox_init(self, spec, ctx) (0x020b6bf8, provisional name): constructor of TextBox. The base Pane is built from spec;
// the text comes from the text block of ctx.
void *TextBox_init(void *selfv, const void *specv, const void *ctxv) {
    TextBoxPane *self = (TextBoxPane *)selfv;
    const TextBoxSpec *spec = (const TextBoxSpec *)specv;
    const PaneCtx *ctx = (const PaneCtx *)ctxv;

    Pane_init((Pane *)self, (const PaneSpec *)spec, (void *)ctxv);
    self->vtable = data_02126b48;
    const u8 *block = (const u8 *)ctx->textBlock + 0xc;
    self->field24 = 0;
    self->field26 = 0;
    self->field2a = 0;
    self->field2c = 0;
    *(u8 *)&self->flags = 0;
    self->text = block + ((const u32 *)block)[spec->textIndex];
    self->field38 = spec->field12;
    self->field28 = spec->field1c;
    self->field2a = spec->field14;
    self->entries = spec->entries;
    self->field2c = spec->field16;
    self->field3a = spec->field1e;
    self->flags.mode = spec->flags;
    self->field30 = spec->field18;
    self->field2e = spec->field1a;
    self->field3c = spec->field20;
    self->field3e = spec->field22;
    self->field40 = spec->field24;
    self->field42 = spec->field26;
    return self;
}

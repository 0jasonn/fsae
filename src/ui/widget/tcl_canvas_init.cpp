#include "types.h"
#include "engine/record_init.h"
#include "ui/widget/ctrl_draw.h"

// TclCanvas_initObj (0x020bbdd8): sets up a text canvas on the 4bpp OBJ tiles of the main or second screen at tilePos (32 tiles
// per row), connects its layout drawer to the text source and clears it. The non-const tilePos decides the load order.
TclCanvas *TclCanvas_initObj(TclCanvas *self, s32 second, s16 *tilePos, const s16 *tileSize, TclTextSource *source, s16 spacing) {
    u8 *charBase = second ? (u8 *)0x6600000 : (u8 *)0x6400000;
    NNS_G2dCharCanvasInitForOBJ1D((u8 *)self, (u32)(charBase + tilePos[1] * 0x400 + tilePos[0] * 0x20), tileSize[0], tileSize[1], 4);
    self->drawer.renderer = self;
    self->drawer.source = source;
    self->drawer.lineSpacing = 0;
    self->drawer.charSpacing = spacing;
    self->canvas.operations->clear(&self->canvas, 0);
    return self;
}

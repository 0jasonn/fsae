#include "engine/functions.h"
#include "knife/message/tcl_text.h"
#include "ui/nameentry_align.h"
#include "knife/message/text_box_api.h"

static const u32 rangeNotFound = 0x0000ffff;

// NNS_G2dCharCanvasDrawChar (0x020c5e00, identified by its signature): draws one character through the canvas's draw callback and returns its advance width.
s32 NNS_G2dCharCanvasDrawChar(const void *canvas, void *source, s32 x, s32 y, s32 color, u16 ch) {
    const NNSG2dCharCanvas *self = (const NNSG2dCharCanvas *)canvas;
    const TclTextSource *token = (const TclTextSource *)source;
    u32 range = NNS_G2dFontFindGlyphIndex(token, ch);
    const NNSG2dFontResource *font;
    NNSG2dGlyph info;
    const NNSG2dGlyphWidth *glyph;
    s32 kind;

    if (range == rangeNotFound) {
        font = token->data;
        range = font->defaultGlyph;
    }

    glyph = NNS_G2dFontGetCharWidthsFromIndex(token, range);
    font = token->data;
    info.width = glyph;
    const NNSG2dFontBitmap *descriptor = font->bitmap;
    info.bitmap = descriptor->glyphs + range * descriptor->cellSize;
    descriptor = font->bitmap;
    kind = descriptor->orientation;

    switch (kind) {
    case 0:
    case 7:
        x += info.width->bearing;
        break;
    case 1:
    case 2:
        x -= descriptor->cellWidth;
        y += info.width->bearing;
        break;
    case 3:
    case 4:
        x -= info.width->bearing + info.width->width;
        y -= descriptor->cellHeight;
        break;
    case 5:
    case 6:
        y -= info.width->bearing + descriptor->cellHeight;
        break;
    }

    const NNSG2dCharCanvasOps *callback = self->operations;
    callback->draw(self, token, x, y, color, &info);
    return info.width->advance;
}

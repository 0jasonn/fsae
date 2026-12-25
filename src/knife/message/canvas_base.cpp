#include "knife/message/icon_canvas.h"
#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_glyph_draw.h"
#include "knife/message/tcl_text.h"

// Return the first character cell touched by the clipped icon rectangle.
// Negative pixel offsets are preserved for CopyNotZero to clip within that cell.
extern "C" void *getCanvasBase(int *outX, int *outY, const NNSG2dCharCanvas *canvas, int x, int y, int w, int h) {
    const int charBytes = Knife_CharBytes(canvas);
    int width = w & 0xff;
    int height = h & 0xff;
    u32 canvasWidth = canvas->width;
    u32 canvasHeight = canvas->height;
    u8 *bits = (u8 *)canvas->pBits;

    if (width == 0) {
        return NULL;
    }

    if (x + width < 0 || y + height < 0) {
        return NULL;
    }

    int right = x + width;
    int bottom = y + height;
    width = 0;
    if (x > 0) {
        width = (u32)x >> 3;
    }
    height = 0;
    if (y > 0) {
        height = (u32)y >> 3;
    }
    right = (u32)(right + 7) >> 3;
    if (canvasWidth <= (u32)right) {
        right = canvasWidth;
    }
    bottom = (u32)(bottom + 7) >> 3;
    if (canvasHeight <= (u32)bottom) {
        bottom = canvasHeight;
    }

    canvasHeight = bottom - height;
    canvasWidth = right - width;
    if ((s32)canvasWidth < 0 || (s32)canvasHeight < 0) {
        return NULL;
    }

    u8 *base = bits + charBytes * (canvas->rowStride * height + width);
    *outX = x >= 0 ? x & 7 : x;
    *outY = y >= 0 ? y & 7 : y;
    return base;
}

#define FONT_BITMAP(font) (((const NNSG2dFontResource *)(font)->data)->bitmap)

// Knife_DrawGlyphLine (0x020a0378, original name from the debug build): draws one glyph at pixel (x, y) of the canvas,
// clipped to the canvas, one 8x8 character cell at a time.
void Knife_DrawGlyphLine(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, int x, int y, int color,
                         const NNSG2dGlyph *glyph) {
    u8 *bits;
    s32 pixelX;
    s32 minX;
    u32 canvasWidth;
    s32 columns;
    s32 minY;
    u8 *cell;
    u32 canvasHeight;
    s32 left;
    s32 height;
    s32 width;
    s32 right;
    s32 bottom;
    s32 top;
    s32 rows;
    s32 rowSkip;
    LC_INFO info;
    s32 charBytes;
    charBytes = Knife_CharBytes(canvas);
    canvasHeight = canvas->height;
    width = glyph->width->width;
    canvasWidth = canvas->width;
    bits = (u8 *)canvas->pBits;
    height = FONT_BITMAP(font)->cellHeight;
    if (width == 0) {
        return;
    }
    if (x + width < 0 || y + height < 0) {
        return;
    }
    left = x <= 0 ? 0 : (u32)x >> 3;
    top = y <= 0 ? 0 : (u32)y >> 3;
    right = (u32)(x + width + 7) >> 3;
    if ((u32)right >= canvasWidth) {
        right = canvasWidth;
    }
    bottom = (u32)(y + height + 7) >> 3;
    if ((u32)bottom >= canvasHeight) {
        bottom = canvasHeight;
    }
    columns = right - left;
    rows = bottom - top;
    if (columns < 0 || rows < 0) {
        return;
    }
    cell = bits + charBytes * (canvas->rowStride * top + left);
    rowSkip = charBytes * (canvas->rowStride - columns);
    if (x >= 0) {
        x &= 7;
    }
    if (y >= 0) {
        y &= 7;
    }
    info.glyph = glyph->bitmap;
    info.color = color - 1;
    info.height = height;
    info.width = width;
    info.glyphDepth = FONT_BITMAP(font)->bitsPerPixel;
    info.canvasDepth = canvas->colorDepth;
    info.rowBits = info.glyphDepth * FONT_BITMAP(font)->cellWidth;
    minX = x - columns * 8;
    minY = y - rows * 8;
    for (; y > minY; y -= 8) {
        pixelX = x;
        info.y = y;
        for (; pixelX > minX; pixelX -= 8) {
            info.dst = cell;
            info.x = pixelX;
            LetterChar(&info);
            cell += charBytes;
        }
        cell += rowSkip;
    }
}
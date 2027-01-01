#include "engine/bmp_canvas.h"
#include "knife/message/tcl_text.h"
#include "ui/widget/tilebuf.h"

// Drawing on a glyph canvas: the glyph drawer and the two empty clear operations (slots 0 to 2 of bmpCanvasOps) and the
// canvas initialisers. (Provisional names.)

#define FONT_BITMAP(font) ((font)->data->bitmap)

static inline int minColor(int value) {
    return value < 0x1f ? value : 0x1f;
}

// A 15-bit colour split into its three channels
struct Rgb {
    u8 r;
    u8 g;
    u8 b;

    Rgb() : r(0), g(0), b(0) {}
    Rgb(int red, int green, int blue) : r(red), g(green), b(blue) {}
    Rgb(u16 color) : r(color & 0x1f), g((color >> 5) & 0x1f), b((color >> 10) & 0x1f) {}

    u16 toU16() const { return r | (g << 5) | (b << 10); }

    // Adds the channels, each one limited to 0x1f
    Rgb &operator+=(Rgb other) {
        r = minColor(r + other.r);
        g = minColor(g + other.g);
        b = minColor(b + other.b);
        return *this;
    }
};

static inline Rgb scaleRgb(Rgb color, int num, int den) {
    return Rgb(color.r * num / den, color.g * num / den, color.b * num / den);
}

static inline void clipRect(Rect *clip, const Point &pos, const Point &size, const Rect *bounds) {
    ClipRectToBounds(clip, &pos, &size, bounds);
}

// BmpCanvas_DrawGlyph (0x020b64fc): draws one glyph into a 16-bit bitmap. The highest pixel value is the plain colour, 0 is
// transparent and the levels between (font smoothing) mix the colour with the pixel below. The bitmap height is a power of
// two: rows wrap around.
void BmpCanvas_DrawGlyph(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font, int x, int y, int color,
                   const NNSG2dGlyph *glyph) {
    Rect clip;
    clipRect(&clip, Point(x, y), Point(glyph->width->width, FONT_BITMAP(font)->cellHeight),
             (const Rect *)canvas->clip);
    if (clip.width() == 0) {
        return;
    }

    u16 inkColor = color;
    Rgb ink(inkColor);
    u32 bpp = FONT_BITMAP(font)->bitsPerPixel;
    u32 mask = (1 << bpp) - 1;
    Rgb palette[4] = {Rgb(), scaleRgb(ink, 1, 3), scaleRgb(ink, 2, 3), ink};
    u16 *bits = (u16 *)canvas->pBits;
    s16 stride = canvas->width;
    s16 height = canvas->height;
    int px;

    for (int row = clip.top; row < clip.bottom; row++) {
        int offset = stride * ((s16)(y + row) & (height - 1));
        for (int col = clip.left; col < clip.right; col++) {
            int index = row * FONT_BITMAP(font)->cellWidth + col;
            int level = (glyph->bitmap[index >> bpp] >> (bpp * (mask - (index & mask)))) & mask;
            if (level == mask) {
                px = x + col;
                bits[offset + px] = inkColor | 0x8000;
            } else if (level > 0) {
                px = x + col;
                Rgb under(bits[offset + px]);
                Rgb shade = scaleRgb(under, mask - level, mask);
                shade += palette[level];
                bits[offset + px] = shade.toU16() | 0x8000;
            }
        }
    }
}

// BmpCanvas_Clear: does nothing
void BmpCanvas_Clear(const NNSG2dCharCanvas *canvas, int color) {
}

// BmpCanvas_ClearArea: does nothing
void BmpCanvas_ClearArea(const NNSG2dCharCanvas *canvas, int color, int x, int y, int width, int height) {
}

// CharCanvas_Init: stores the fields of the canvas
extern "C" void CharCanvas_Init(NNSG2dCharCanvas *canvas, void *pixels, u32 width, u32 height, u32 depth,
                                const NNSG2dCharCanvasOps *operations, const void *clip) {
    canvas->height = height;
    canvas->colorDepth = depth;
    canvas->pBits = pixels;
    canvas->width = width;
    canvas->operations = operations;
    canvas->clip = clip;
}

// The operations of a bitmap canvas.
const NNSG2dCharCanvasOps bmpCanvasOps = {BmpCanvas_DrawGlyph, BmpCanvas_Clear, BmpCanvas_ClearArea};

// BmpCanvas_Init: CharCanvas_Init with the operations of a bitmap canvas
void BmpCanvas_Init(NNSG2dCharCanvas *canvas, void *pixels, u32 width, u32 height, u32 depth, const void *clip) {
    CharCanvas_Init(canvas, pixels, width, height, depth, &bmpCanvasOps, clip);
}

#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_canvas.h"
#include "sdk/mi/mi_memory.h"
#include "knife/message/icon_canvas.h"
#include "sdk/math/math_minmax.h"
#include "knife/message/knife_message.h"
#include "knife/message/knife_glyph_draw.h"
#include "knife/message/tcl_text.h"
#include "knife/app/knife_app.h"
#include "ui/message.h"
#include "engine/player.h"

// The text of the message window. First Knife's character canvas drawing after NNS g2d's char canvas (cell size and
// colour word helpers, clearing of cells, areas and the whole canvas, the glyph bit reader and the glyph drawing), then
// MessageTextRender, the text renderer of the message window: canvas clearing and set up, getters and setters, the tag
// handlers, the drawing of button and picture icons and the palette changes. The names of setField34, setField35,
// clearField36, getField36 and setSceneInfo are provisional.

using namespace Knife::Message;

typedef struct MsgPictogramTable {
    u16 entry[0x1f];
} MsgPictogramTable;

typedef struct MsgButtonTable {
    u16 entry[14];
} MsgButtonTable;

static const u8 msgColorTypeIndexTable[] = {2, 0, 2, 3, 3, 17, 18, 19}; // index into msgColorPaletteTable
static const u32 msgVoiceSoundTable[] = {0, 0x86, 0x87, 0x92};          // sound request of each voice

// Palette and colour of each index
static const u8 msgColorPaletteTable[] = {
    0x03, 0x02, 0x30, 0x10, 0x11, 0x12, 0x13, 0x13, 0x21, 0x22, 0x24, 0x24, 0x31, 0x32, 0x35, 0x31,
};

// Colour maps for the glyphs of the 4 bit canvases: 16 colours for the left pixel of a byte, then the same for the
// right one
static const u8 glyphColorMap2[] = {
    0x0f, 0x01, 0x02, 0x08, 0x09, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x80, 0x90, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

static const u8 glyphColorMap0[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x00,
    0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0x00,
};

static const u8 glyphColorMap1[] = {
    0x0f, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

// Drawing functions of the canvas of the message window
static const NNSG2dCharCanvasOps msgCanvas_ops = {Knife_DrawGlyphLine, Knife_ClearContinuous, Knife_ClearAreaLine};

static const u8 glyphColorMap3[] = {
    0x0f, 0x01, 0x02, 0x03, 0x06, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x30, 0x60, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

static const u8 glyphColorMap4[] = {
    0x0f, 0x01, 0x02, 0x05, 0x0e, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x50, 0xe0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

static const u8 glyphColorMap5[] = {
    0x0f, 0x01, 0x02, 0x0b, 0x0c, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0xb0, 0xc0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

static const u8 glyphColorMap6[] = {
    0x0f, 0x01, 0x02, 0x03, 0x0e, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x30, 0xe0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};

// The colour map of each text state
static const u8 *glyphColorMapTable[] = {
    glyphColorMap0, glyphColorMap1, glyphColorMap2, glyphColorMap3, glyphColorMap4, glyphColorMap5, glyphColorMap6,
};

// Bytes of one 8x8 cell at the canvas colour depth: 64 pixels at 8 bits, 32 at 4 bits
s32 Knife_CharBytes(const NNSG2dCharCanvas *canvas) {
    return canvas->colorDepth * 64 / 8;
}

// SpreadColor32 (0x0209fcdc): fills a word with the colour of one pixel (4 or 8 bits for each pixel)
u32 SpreadColor32(const NNSG2dCharCanvas *canvas, int color) {
    u32 pattern;

    if (canvas->colorDepth == 4) {
        pattern = color | (color << 4);
        pattern |= pattern << 8;
        color = pattern | (pattern << 16);
    } else {
        pattern = color | (color << 8);
        color = pattern | (pattern << 16);
    }
    return color;
}

// ClearChar (0x0209fcfc, original name from the debug build): fills the rectangle (x, y, w, h) of one 8x8 cell at
// base with the colour spread over a word; depth is the number of bits per pixel (4 or 8)
void ClearChar(void *base, s32 x, s32 y, s32 w, s32 h, u32 fill, s32 depth) {
    u32 left, right, lo, hi;
    u32 *p, *end;
    if (w == 8 && h == 8) {
        MIi_CpuClearFast(fill, base, depth * 8);
        return;
    }
    if (depth == 4) {
        left = x * 4;
        right = 32 - (left + w * 4);
        lo = ((0xffffffffUL >> left) << (right + x * 4)) >> right;
        p = (u32 *)base + y;
        end = p + h;
        hi = fill & lo;
        lo = ~lo;
        for (; p < end; p++) {
            *p = (*p & lo) | hi;
        }
        return;
    }
    {
        u32 maskHi, maskLo;
        u32 bitsLo, bitsHi;
        left = x * 8;
        right = 64 - (left + w * 8);
        maskLo = 0xffffffffUL >> left;
        if (right >= 32) {
            s32 r = right - 32;
            maskLo = (maskLo << (left + r)) >> r;
        } else {
            maskLo <<= left;
        }
        maskHi = 0xffffffffUL << right;
        if (left >= 32) {
            s32 l = left - 32;
            maskHi = (maskHi >> (l + right)) << l;
        } else {
            maskHi >>= right;
        }
        p = (u32 *)base + y * 2;
        bitsHi = fill & maskHi;
        end = p + h * 2;
        bitsLo = fill & maskLo;
        maskLo = ~maskLo;
        maskHi = ~maskHi;
        for (; p < end; p += 2) {
            p[0] = (p[0] & maskLo) | bitsLo;
            p[1] = (p[1] & maskHi) | bitsHi;
        }
    }
}

// Knife_ClearAreaLine (0x0209fe2c, original name from the debug build): fills the rectangle (x, y, w, h) of a char
// canvas with one colour. The cells touched are cleared one by one with ClearChar, which gets the part of the cell
// that lies inside the rectangle.
void Knife_ClearAreaLine(const NNSG2dCharCanvas *canvas, int color, int x, int y, int w, int h) {
    s32 cx;
    s32 height;
    s32 endX;
    s32 bottom;
    u8 *cell;
    s32 bytes;
    s32 yh;
    u32 fill;
    s32 cellY;
    s32 endY;
    s32 xw;
    s32 right;
    s32 top;
    u8 *row;
    s32 left;
    s32 cellX;
    s32 depth;
    s32 rowStride;

    xw = x + w;
    yh = y + h;
    fill = SpreadColor32(canvas, color);
    cellY = y & ~7;
    cellX = x & ~7;
    endX = (xw + 7) & ~7;
    endY = (yh + 7) & ~7;
    bytes = Knife_CharBytes(canvas);
    rowStride = canvas->rowStride * bytes;
    depth = canvas->colorDepth;
    row = (u8 *)canvas->pBits + bytes * ((cellY / 8) * canvas->rowStride + cellX / 8);

    for (; cellY < endY; cellY += 8) {
        if (cellY < y) {
            top = y - cellY;
        } else {
            top = 0;
        }
        bottom = yh - cellY;
        if (bottom > 8) {
            bottom = 8;
        }
        height = bottom - top;
        cell = row;
        for (cx = cellX; cx < endX; cx += 8) {
            if (cx < x) {
                left = x - cx;
            } else {
                left = 0;
            }
            right = xw - cx;
            if (right > 8) {
                right = 8;
            }
            ClearChar(cell, left, top, right - left, height, fill, depth);
            cell += bytes;
        }
        row += rowStride;
    }
}

// Knife_ClearContinuous(NNSG2dCharCanvas const*, int) (0x0209ffb8): fills the whole canvas with one colour
void Knife_ClearContinuous(const NNSG2dCharCanvas *canvas, int color) {
    u32 spread = SpreadColor32(canvas, color);

    MIi_CpuClearFast(spread, canvas->pBits, canvas->width * canvas->height * Knife_CharBytes(canvas));
}

// NNSi_G2dBitReaderRead(NNSiG2dBitReader*, int) (0x0209ffec): reads bits most significant first
u32 NNSi_G2dBitReaderRead(NNSiG2dBitReader *reader, int bits) {
    int left = reader->bitsLeft;
    u32 cur = reader->bitBuf;
    u32 value;

    if (left < bits) {
        u8 *src = reader->ptr;
        int remain = bits - left;

        reader->ptr = src + 1;
        reader->bitBuf = *src;
        reader->bitsLeft = 8;
        value = NNSi_G2dBitReaderRead(reader, remain) | (cur << remain);
    } else {
        int rest = left - bits;

        value = cur >> rest;
        reader->bitsLeft = rest;
    }
    return value & (0xff >> (8 - bits));
}

// LetterChar(LC_INFO*) (0x020a004c): draws the part of one glyph that falls into the character cell at info->dst. Pixel
// value 0 is transparent; on a 4 bit canvas all other pixels get entry 4 of the current colour map.
void LetterChar(LC_INFO *info) {
    const u8 *glyph;
    int x;
    int srcX;
    int srcY;
    int y;
    u32 xStart;
    int bit;
    int yStart;
    u32 *row;
    u32 *rowEnd;
    u32 rowBits;
    u32 xEnd;
    int yEnd;
    u32 pos;
    int depth;
    u32 *dst;

    x = info->x;
    y = info->y;
    xStart = MATH_IMax(x, 0);
    yStart = MATH_IMax(y, 0);
    xEnd = MATH_IMin(8, x + info->width);
    yEnd = MATH_IMin(8, y + info->height);
    srcY = -MATH_IMin(y, 0);
    srcX = -MATH_IMin(x, 0);
    const int glyphDepth = info->glyphDepth;
    rowBits = info->rowBits;
    bit = srcY * rowBits + glyphDepth * srcX;
    depth = info->canvasDepth;
    xStart *= depth;
    xEnd *= depth;
    glyph = info->glyph;

    if (depth == 4) {
        int color = info->color;

        dst = (u32 *)info->dst;
        row = dst + yStart;
        rowEnd = dst + yEnd;
        for (; row < rowEnd; row++) {
            NNSiG2dBitReader reader;
            u32 word = *row;

            NNSi_G2dBitReaderInit(&reader, glyph + (u32)bit / 8);
            NNSi_G2dBitReaderRead(&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 4) {
                if (NNSi_G2dBitReaderRead(&reader, glyphDepth) != 0) {
                    u32 value = color + glyphColorMapTable[*(u32 *)&msgSelectState[4]][4];
                    word = (word & ~(0xf << pos)) | (value << pos);
                }
            }
            *row = word;
            bit += rowBits;
        }
    } else {
        int color = info->color;
        u32 *dst = (u32 *)info->dst;
        u32 *row = dst + yStart * 2;
        u32 *rowEnd = dst + yEnd * 2;

        for (; row < rowEnd; row += 2) {
            NNSiG2dBitReader reader;
            u32 low = row[0];
            u32 high = row[1];

            NNSi_G2dBitReaderInit(&reader, glyph + (u32)bit / 8);
            NNSi_G2dBitReaderRead(&reader, bit % 8);
            for (pos = xStart; pos < xEnd; pos += 8) {
                int value = NNSi_G2dBitReaderRead(&reader, glyphDepth);
                if (value != 0) {
                    if (pos < 32) {
                        low = (low & ~(0xff << pos)) | ((color + value) << pos);
                    } else {
                        high = (high & ~(0xff << (pos - 32))) | ((color + value) << (pos - 32));
                    }
                }
            }
            row[1] = high;
            row[0] = low;
            bit += rowBits;
        }
    }
}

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

#define FONT_BITMAP(font) ((font)->data->bitmap)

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

// MessageTextRender::clearCanvasLine(long, long, long) (0x020a0508): fills cells of the canvas with a colour
void MessageTextRender::clearCanvasLine(s32 line, s32 lines, s32 color) {
    u32 spread = SpreadColor32(&canvas, color);
    u8 *dst = (u8 *)canvas.pBits + line * canvas.width * Knife_CharBytes(&canvas);
    s32 size = canvas.width * lines * Knife_CharBytes(&canvas);

    MIi_CpuClearFast(spread, dst, size);
}

// MessageTextRender::setField35 (0x020a0564): stores the byte at +0x35
void MessageTextRender::setField35(u8 value) {
    glyphOffsetY = value;
}

// MessageTextRender::setField34 (0x020a056c): stores the byte at +0x34
void MessageTextRender::setField34(u8 value) {
    lineHeight = value;
}

extern "C" void NNS_G2dCharCanvasInitForBG(void *canvas, void *bits, s32 cellWidth, s32 cellHeight, s32 depth);

// MessageTextRender::initWithCanvas(void*, void*, unsigned short, unsigned long, unsigned long, unsigned long, unsigned
// long) (0x020a0574): sets up the canvas from the pixel size (cells are 8 pixels), links the application field and
// clears the offset
void Knife_Message_MessageTextRender_initWithCanvas(void *a, void *bits, void *buffer, u16 palette, u32 x, u32 y, u32 width,
                                                    u32 height) {
    MessageTextRender *self = (MessageTextRender *)a;

    NNS_G2dCharCanvasInitForBG(&self->canvas, bits, width >> 3, height >> 3, 4);
    self->drawer.source = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(buffer, width >> 3, height >> 3, x >> 3, y >> 3, 0x20, palette & 0x3ff, 0);
    self->buffer = buffer;
    self->offsetX = 0;
    self->offsetY = 0;
}

// MessageTextRender::clearField36 (0x020a0624): clears the byte at +0x36
void MessageTextRender::clearField36(void) {
    textDrawn = 0;
}

// MessageTextRender::getField36 (0x020a0630): reads the byte at +0x36
u8 MessageTextRender::getField36(void) const {
    return textDrawn;
}

// MessageTextRender::setSceneInfo (0x020a0638): stores the scene block pointer at +0x38
void MessageTextRender::setSceneInfo(void *info) {
    sceneInfo = (KNIFE_MSGSYS *)info;
}

// MessageTextRender::onReadPlainText(Text const*) (0x020a0640): draws the first character
// of the text at the current position and advances the position. While the window closes it queues the line changes;
// otherwise a character other than 0x120 plays the sound of the voice once per step.
void MessageTextRender::onReadPlainText(const Text *text) {
    Text copy;
    u32 ch;
    NNSG2dFont *font;
    s16 advance;
    KNIFE_MSGSYS *msg;

    copy = *text;
    msg = sceneInfo;
    if (msg->savedPalette & 0x80) {
        Knife_palletChange(msg, msg->savedPalette & 0x3f);
        sceneInfo->savedPalette = 0;
    }
    ch = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    canvas.operations = &msgCanvas_ops;
    *(u32 *)(msgSelectState + 4) = sceneInfo->textColor;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&canvas, font, offsetX, offsetY + (s8)glyphOffsetY, 1, (u16)ch);
    textDrawn = 1;
    offsetX = offsetX + advance;
    msg = sceneInfo;
    if (msg->openMode == 2) {
        msg->stepTimer = 0x78;
        sceneInfo->lineQueue[0] = 0x5e;
        sceneInfo->lineQueue[1] = 0x73;
    } else if (ch != 0x120 && msg->voice != 0 && msg->voiceTimer == 0) {
        msg->voiceTimer = 4;
        SoundReq(msgVoiceSoundTable[sceneInfo->voice]);
    }
    sceneInfo->isCharDrawn = 1;
}

// Starts a new line in the message window: requests the line change that fits the line state, switches to the other
// text line and sets the short wait that follows (none of the request when the box is closing, openMode 2, but the line
// state).
void MessageTextRender::onReadNewLine(void) {
    if (sceneInfo->openMode != 2) {
        sceneInfo->waitTimer = 2;
    } else {
        sceneInfo->lineState = 3;
    }
    switch (sceneInfo->lineState) {
    case 0: sceneInfo->lineChangeReq = 1; break;
    case 2: sceneInfo->subState = 5; break;
    default: sceneInfo->subState = 4; break;
    }
    sceneInfo->lineState = (sceneInfo->lineState ^ 1) | 2;
    sceneInfo->isCharDrawn = 0;
    if (sceneInfo->noTelopWait != 0) {
        sceneInfo->waitTimer = 1;
    }
}

// MessageTextRender::onReadWaitTag(int) (0x020a0814): a wait value of 0xff sets the wait flag, others are stored as the
// count
void MessageTextRender::onReadWaitTag(int value) {
    if (value == 0xff) {
        sceneInfo->waitFlag = 1;
    } else {
        sceneInfo->waitCount = value;
    }
}

// MessageTextRender::setOffset (0x020a082c): stores the x and y offsets of the text
void MessageTextRender::setOffset(s32 x, s32 y) {
    offsetX = x;
    offsetY = y;
}

// MessageTextRender::onReadAutoTag (0x020a0838): stores the byte at +0xdc of the scene block
void MessageTextRender::onReadAutoTag(int value) {
    sceneInfo->stepTimer = value;
}

// MessageTextRender::onReadSyncTag() (0x020a0844): flags the wait and, unless the scene is in mode 2, turns a waiting
// sync into wait mode 6
void MessageTextRender::onReadSyncTag(void) {
    sceneInfo->waitFlag = 1;
    if (sceneInfo->openMode != 2 && msgSelectState[0] == 1) {
        sceneInfo->subState = 6;
        msgSelectState[8] = msgSelectState[0] = 2;
    } else {
        sceneInfo->subState = 2;
    }
}

// MessageTextRender::onReadNextTag() (0x020a0898): an empty tag handler (named after its vtable slot, the debug build
// has no name)
void MessageTextRender::onReadNextTag(u32 value) {
}

// The select-tag state (0x0217d350, +4 is read as msgGlyphColorMapIndex elsewhere) and the choice block of the message
// box (0x0217d358). They are defined here: the ROM addresses them through one base register and has two literal pool
// entries for msgSelectState.
u8 msgSelectState[8];
u8 msgChoiceBlock[0x14];

// MessageTextRender::onReadSelectTag() (0x020a089c): clears the choice state once and marks a choice as pending
void MessageTextRender::onReadSelectTag(void) {
    if (msgSelectState[0] == 1) {
        return;
    }
    MIi_CpuClearFast(0, msgSelectState, 4);
    MIi_CpuClearFast(0, msgChoiceBlock, 0x14);
    msgSelectState[0] = 1;
    msgChoiceBlock[0] = 1;
}

// MessageTextRender::onReadTextSETag(Voice) (0x020a08f0): stores the voice of the speech tag (voices 0 to 3 only)
void MessageTextRender::onReadTextSETag(Voice voice) {
    switch (voice) {
    case VOICE_0:
    case VOICE_1:
    case VOICE_2:
    case VOICE_3:
        sceneInfo->voice = voice;
        break;
    }
}

// Copies the pixels [srcX, endX) of one 4bpp tile row to dstX onwards and leaves the pixels alone where the source is
// 0.
static inline void copyRowNotZero(u8 *src, u8 *dst, u32 srcX, u32 dstX, s32 endX) {
    if (srcX < endX) {
        for (; srcX < endX; dstX++, srcX++) {
            u8 pixels = src[srcX >> 1];
            u32 old = dst[dstX >> 1];
            s32 color = (srcX & 1) ? (pixels >> 4) & 0xf : pixels & 0xf;
            if (color != 0) {
                if (dstX & 1) {
                    pixels = (old & 0xf) | (color << 4);
                } else {
                    pixels = (old & 0xf0) | color;
                }
                dst[dstX >> 1] = pixels;
            }
        }
    }
}

// CopyNotZero (0x020a0918): draws a 4bpp tile shifted right by leftCol pixels over two neighbouring tiles; colour 0 is
// transparent. The row offset and the size are not used.
void CopyNotZero(int leftCol, int rowOffset, u8 *srcTile, u8 *dstTile, u16 size) {
    u8 count = 8 - leftCol;
    for (u32 row = 0; row < 8; row++) {
        copyRowNotZero(&srcTile[row * 4], &dstTile[row * 4], 0, leftCol, count);
    }
    if (leftCol != 0) {
        u8 *nextTile = dstTile + 0x20;
        for (u32 row = 0; row < 8; row++) {
            copyRowNotZero(&srcTile[row * 4], &nextTile[row * 4], (u8)(8 - leftCol), 0, 8);
        }
    }
}

// IconToCanvas (0x020a0a18): draws a 16x16 icon (four 8x8 tiles, 0x20 bytes each, in the
// order top left, top right, bottom left, bottom right) into the canvas at (x, y), merging only the nonzero pixels
void IconToCanvas(u8 *icon, const NNSG2dCharCanvas *canvas, int x, int y) {
    int outX;
    int outY;
    u8 *base;

    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x40, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x20, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x60, base, 0x20);
    }
}

// MessageTextRender::onReadPictTag(Pictogram) (0x020a0b64): pictogram 0x1c switches the frame
// off; the others set the palette of the window and draw the icon at the current position
void MessageTextRender::onReadPictTag(Pictogram pictogram) {
    MsgPictogramTable table = {{
        0, 0x92, 0x14, 0x12, 0x16, 0x17, 0x14, 0x1e, 0x13, 0, 0xc8, 0x49, 0x15, 0x11, 0x4d, 0x8a, 0xe, 0xf, 0x4b,
        0xc, 0x1f, 0x60, 0x1a, 0x59, 0x98, 0x5b, 0x5c, 0x50, 0x5b, 0x16, 0x17,
    }};
    u16 packed = table.entry[pictogram];
    u16 cell;
    BOOL alt;
    u8 *sheet;
    KNIFE_MSGSYS *msg;

    if (pictogram == 0x1c) {
        Knife_msgFrameDma(sceneInfo, 0);
        return;
    }
    cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    msg = sceneInfo;
    msg->savedPalette = msg->palletBits | 0x80;
    Knife_palletChange(sceneInfo, (u8)(((cell & 0xf000) >> 8) | 0x81));
    sceneInfo->isCharDrawn = 0;
    alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &canvas, offsetX, offsetY + (s8)glyphOffsetY);
    offsetX = offsetX + 0x10;
}

// MessageTextRender::onReadButtonTag(Button) (0x020a0c90): sets the window palette and draws the
// icon of the button (buttons 3 and 4 use fixed cells)
void MessageTextRender::onReadButtonTag(Button button) {
    MsgButtonTable table = {{0, 0xc0, 0xc1, 0xc0, 0xc0, 0xc2, 0xc3, 0, 0, 0xdd, 0xc4, 0xc7, 0xc5, 0xc6}};
    u16 packed = table.entry[button];
    u16 cell;
    BOOL alt;
    u8 *sheet;
    KNIFE_MSGSYS *msg;

    cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    msg = sceneInfo;
    msg->savedPalette = msg->palletBits | 0x80;
    Knife_palletChange(sceneInfo, (u8)(((cell & 0xf000) >> 8) | 0x81));
    sceneInfo->isCharDrawn = 0;
    alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    if (button == 3) {
        cell = 0x21;
    }
    if (button == 4) {
        cell = 0x22;
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &canvas, offsetX, offsetY + (s8)glyphOffsetY);
    offsetX = offsetX + 0x10;
}

// MessageTextRender::onReadBlankTag(int) (0x020a0dac): moves the text x position by a blank of value pixels
void MessageTextRender::onReadBlankTag(int value) {
    offsetX = offsetX + (s16)value;
}

// The empty tag handlers (center, right, size and the two ruby tags below) have no name in the debug build
void MessageTextRender::onReadCenterTag(void) {
}

// Empty: the right alignment tag has no effect in the message window.
void MessageTextRender::onReadRightTag(void) {
}

// Empty: the size tag has no effect in the message window.
void MessageTextRender::onReadSizeTag(int value) {
}

// MessageTextRender::onReadColorTag(ColorType) (0x020a0dcc): clears the colour reset flag and sets the palette of the
// colour given by the two tables
void MessageTextRender::onReadColorTag(ColorType colorType) {
    u8 index;
    u8 palette;

    index = msgColorTypeIndexTable[colorType];
    palette = msgColorPaletteTable[index];
    sceneInfo->savedPalette = 0;
    Knife_Message_MessageTextRender_changePalette(this, palette);
}

// MessageTextRender::changePalette (0x020a0dfc): sets the palette bits of the scene; a change of the upper bits moves
// the pen to the next cell. The rest of the row (two cell rows) gets the new palette.
void Knife_Message_MessageTextRender_changePalette(MessageTextRender *self, u8 palette) {
    u8 cellPalette;
    KNIFE_MSGSYS *msg;
    u8 *base;
    s16 count;
    u8 *cell;
    u8 column;

    if ((self->sceneInfo->palletBits & 0x30) != (palette & 0x70)) {
        self->sceneInfo->palletBits = palette & 0x3f;
        if (self->offsetX - self->sceneInfo->isCharDrawn > 0) {
            self->offsetX = (self->offsetX + 7) & 0xf8;
        }
    } else {
        self->sceneInfo->palletBits = palette & 0x3f;
    }
    self->sceneInfo->textColor = palette & 0x0f;
    column = self->offsetX / 8;
    count = 0x1e - column;
    msg = self->sceneInfo;
    if (msg->openMode == 2) {
        base = msg->cellRows[0];
    } else {
        base = msg->cellRows[msg->lineIndex << 1];
    }
    cell = base + column;
    if (count < 0) {
        count = 0;
    }
    if (count-- != 0) {
        cellPalette = palette & 0x30;
        do {
            cell[0] = cell[0x1e] = cellPalette;
            cell++;
        } while (count-- != 0);
    }
}

// Empty: the message window does not draw ruby text.
void MessageTextRender::onReadRubyBeginTag(const Text *text) {
}

// Empty: the message window does not draw ruby text.
void MessageTextRender::onReadRubyEndTag(void) {
}

// MessageTextRender::onTerminate() (0x020a0edc): ends the message, a waiting message is closed in two steps
void MessageTextRender::onTerminate(void) {
    KNIFE_MSGSYS *scene = sceneInfo;

    if (scene->openMode != 2 && msgSelectState[0] == 1) { scene->subState = 6; msgSelectState[8] = msgSelectState[0] = 2; } else scene->subState = 2;
}

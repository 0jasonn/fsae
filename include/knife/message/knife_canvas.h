#ifndef KNIFE_MESSAGE_KNIFE_CANVAS_H
#define KNIFE_MESSAGE_KNIFE_CANVAS_H

#include "types.h"

struct NNSG2dCharCanvas;
struct NNSG2dFont;
struct NNSG2dGlyph;

// Block sizes of a block layout canvas as one word (the same bytes as blockShiftX and blockShiftY).
typedef struct NNSG2dCharCanvasBlockShifts {
    u32 x : 8; // log2 block width in cells
    u32 y : 8; // log2 block height in cells
    u32 rest : 16;
} NNSG2dCharCanvasBlockShifts;

struct NNSG2dCharCanvasOps {
    void (*draw)(const NNSG2dCharCanvas *canvas, const NNSG2dFont *font,
                 s32 x, s32 y, s32 color, const NNSG2dGlyph *glyph);
    void (*clear)(const NNSG2dCharCanvas *canvas, u32 color);
    void (*clearArea)(const NNSG2dCharCanvas *canvas, u32 color, s32 x, s32 y, s32 width, s32 height);
};

// NitroSDK character canvas (NNSG2dCharCanvas): a buffer of 8x8 character cells.
typedef struct NNSG2dCharCanvas {
    void *pBits;   // 0x00: character data
    u32 width;     // 0x04: width in cells
    u32 height;    // 0x08: height in cells
    u8 colorDepth; // 0x0c: bits per pixel, 4 or 8
    union {
        s32 rowStride; // 0x10: cells between rows for linear layouts
        const void *clip; // 0x10: clip rectangle of a 16-bit bitmap canvas
        struct {
            u8 blockShiftX; // 0x10: log2 block width in cells
            u8 blockShiftY; // 0x11: log2 block height in cells
            u8 blockUnused[2];
        };
        NNSG2dCharCanvasBlockShifts blockShifts; // 0x10: the same as one word
    };
    const NNSG2dCharCanvasOps *operations; // 0x14
} NNSG2dCharCanvas;

// NitroSDK bit reader (NNSiG2dBitReader): reads bits from a byte stream, most significant bit first.
typedef struct NNSiG2dBitReader {
    u8 *ptr;       // 0x00: next byte to load
    s8 bitsLeft;   // 0x04: unread bits in bitBuf
    u8 bitBuf;     // 0x05: last byte loaded
} NNSiG2dBitReader;

s32 Knife_CharBytes(const NNSG2dCharCanvas *canvas);
u32 SpreadColor32(const NNSG2dCharCanvas *canvas, int color);
void Knife_ClearContinuous(const NNSG2dCharCanvas *canvas, s32 color);
#ifdef __cplusplus
extern "C" {
#endif
// Fills the part (x, y, w, h) of one 8x8 cell at base with the colour spread over a word (depth: bits per pixel)
void ClearChar(void *base, s32 x, s32 y, s32 w, s32 h, u32 fill, s32 depth);
void Knife_ClearAreaLine(const NNSG2dCharCanvas *canvas, int color, int x, int y, int w, int h);
#ifdef __cplusplus
}
#endif
u32 NNSi_G2dBitReaderRead(NNSiG2dBitReader *reader, int bits);
static inline void NNSi_G2dBitReaderInit(NNSiG2dBitReader *reader, const u8 *data) {
    reader->bitsLeft = 0;
    reader->bitBuf = 0;
    reader->ptr = (u8 *)data;
}

#endif

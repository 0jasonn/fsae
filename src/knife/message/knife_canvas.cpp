#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_canvas.h"

// Functions in this file (original names from the debug build):
//   Knife_CharBytes is named Knife_CharBytes here (bytes of one cell)
//   and SpreadColor32 (0x0209fcdc)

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

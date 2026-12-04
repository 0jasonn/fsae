#ifndef KNIFE_MESSAGE_TCL_TEXT_H
#define KNIFE_MESSAGE_TCL_TEXT_H

// Text run state and helpers of the TCL text layer (0x020b68c8 - 0x020b6b3c). Names are provisional.

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"

struct NNSG2dGlyphWidth {
    s8 bearing;
    u8 width;
    s8 advance;
};

struct NNSG2dFontBitmap {
    u8 cellWidth;
    u8 cellHeight;
    u16 cellSize;
    s8 baselinePos;
    u8 maxCharWidth;
    u8 bitsPerPixel;
    u8 orientation;
};

struct NNSG2dFontResource {
    u16 unknown;
    u16 defaultGlyph;
    NNSG2dGlyphWidth defaultEntry;
    NNSG2dFontBitmap *bitmap;
};

struct NNSG2dGlyph {
    const NNSG2dGlyphWidth *width;
    const u8 *bitmap;
};

// Font (NNSG2dFont): +0x00 font resource (NNSG2dFontResource), +0x04 read function (takes the cursor, returns the next code
// unit). The TCL text layer calls it a text source.
typedef struct NNSG2dFont {
    void *data;
    u16 (*readChar)(const u16 **cursor);
} NNSG2dFont;
typedef NNSG2dFont TclTextSource;

// Run state used by TclText_RunLine. Offsets follow the original layout.
typedef struct TclText {
    const NNSG2dCharCanvas *renderer; // +0x00
    TclTextSource *source;      // +0x04
    s32 advance;                // +0x08
    u32 unk_0c;                 // +0x0c
    const u16 *cursor;          // +0x10
    s32 penX;                   // +0x14
    s32 penY;                   // +0x18
    s32 color;                  // +0x1c
    u32 unk_20;                 // +0x20
    u8 pendingAdvance;          // +0x24
} TclText;

extern "C" {
void TclText_RunLine(TclText *self, const u16 *end, void *ctx);
void TclText_DispatchTag(void *ctx, s32 code, TclText *self);
s8 TclText_DrawChar(const NNSG2dCharCanvas *canvas, const TclTextSource *font, int x, int y, int color, u16 ch);
}

#endif

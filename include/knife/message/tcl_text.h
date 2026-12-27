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
    u8 glyphs[1];        // 0x08: the bitmaps, cellSize bytes each
};

// Glyph widths of a range of glyphs (CWDH block of an NFTR file)
struct NNSG2dFontWidth {
    u16 first;           // 0x00: glyph range, inclusive
    u16 last;            // 0x02
    NNSG2dFontWidth *next; // 0x04
    NNSG2dGlyphWidth widths[1]; // 0x08
};

// Characters of a range and their glyphs (CMAP block)
struct NNSG2dFontCodeMap {
    u16 first;           // 0x00: character range, inclusive
    u16 last;            // 0x02
    u16 method;          // 0x04: 0 consecutive glyphs from data[0], 1 one glyph per character, 2 data[0] sorted pairs from data[1]
    u16 unk_06;
    NNSG2dFontCodeMap *next; // 0x08
    u16 data[1];         // 0x0c
};

// Body of the FINF block of an NFTR file
struct NNSG2dFontResource {
    u8 unk_00;
    s8 lineHeight;       // 0x01: added to the line spacing
    u16 defaultGlyph;    // 0x02: glyph of the characters that the font does not have
    NNSG2dGlyphWidth defaultEntry; // 0x04
    u8 encoding;         // 0x07: index into textBox_charReaderTable
    NNSG2dFontBitmap *bitmap; // 0x08
    NNSG2dFontWidth *widths;  // 0x0c
    NNSG2dFontCodeMap *codeMaps; // 0x10
};

struct NNSG2dGlyph {
    const NNSG2dGlyphWidth *width;
    const u8 *bitmap;
};

// Font (NNSG2dFont): +0x00 font resource (NNSG2dFontResource), +0x04 read function (takes the cursor, returns the next code
// unit). The TCL text layer calls it a text source.
typedef struct NNSG2dFont {
    NNSG2dFontResource *data;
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

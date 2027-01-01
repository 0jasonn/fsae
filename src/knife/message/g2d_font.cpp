#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_box_api.h"
#include "knife/message/tcl_layout.h"
#include "knife/message/text_stream_api.h"

// NITRO-System 2D font (0x020c4dc8 to 0x020c5180): character code to glyph index and width lookups, choice of the
// character reader, and the measuring of lines and text blocks. Most names are provisional.

// Font_GetGlyphIndex: maps value through the range entry. The kind halfword at +4
// selects the rule: 0 base at +0xc plus value - low (low at +0), 1 a halfword table at +0xc indexed by value - low, 2 a
// binary search of the count at +0xc (records of two halfwords, key then value, from +0xe); 0xffff for other kinds or
// when no key matches.
u32 Font_GetGlyphIndex(NNSG2dFontCodeMap *entry, u32 value) {
    // One record of method 2
    struct CodePair {
        u16 code;
        u16 glyph;
    };
    u32 result;
    CodePair *first;
    CodePair *last;
    CodePair *mid;
    s32 index;
    u16 kind;

    result = 0xffff;
    kind = entry->method;
    switch (kind) {
    case 0:
        result = (u16)(entry->data[0] + (value - entry->first));
        break;
    case 1:
        result = entry->data[value - entry->first];
        break;
    case 2:
        first = (CodePair *)&entry->data[1];
        last = first + (entry->data[0] - 1);
        if (first <= last) {
            do {
                index = (last - first) / 2;
                mid = first + index;
                if (mid->code < value) {
                    first = mid + 1;
                } else if (value < mid->code) {
                    last = mid - 1;
                } else {
                    result = mid->glyph;
                    break;
                }
            } while (first <= last);
        }
        break;
    }
    return result;
}

// Reads the next character of a text and advances the cursor
typedef u16 (*ReadCharFunc)(const u16 **cursor);

// The character readers by encoding (NNSG2dFontResource.encoding)
static const ReadCharFunc charReaderTable[4] = {
    (ReadCharFunc)TextStream_ReadUtf8,
    (ReadCharFunc)TextStream_ReadU16,
    (ReadCharFunc)TextStream_ReadSjis,
    (ReadCharFunc)TextStream_ReadU8,
};

// Sets up the font from its file, with the character reader for the encoding of the font.
void NNS_G2dFontInitAuto(NNSG2dFont *self, void *file) {
    NftrFont_Init(file, self);
    self->readChar = charReaderTable[self->data->encoding];
}

// Sets up the font from its file for UTF-16 texts.
void NNS_G2dFontInitUTF16(NNSG2dFont *self, void *file) {
    NftrFont_Init(file, self);
    self->readChar = (ReadCharFunc)TextStream_ReadU16;
}

// NNS_G2dFontFindGlyphIndex (provisional name): walks the list at +0x10 of the head record for the entry whose inclusive halfword range
// holds value and returns Font_GetGlyphIndex on it; 0xffff when none matches.
u32 NNS_G2dFontFindGlyphIndex(const NNSG2dFont *self, u32 value) {
    NNSG2dFontCodeMap *entry;

    entry = self->data->codeMaps;
    while (entry != NULL) {
        if (entry->first <= value && value <= entry->last) {
            return Font_GetGlyphIndex(entry, value);
        }
        entry = entry->next;
    }
    return 0xffff;
}

// NNS_G2dFontGetCharWidthsFromIndex (provisional name): the record of the list at +0xc of the head whose inclusive range holds value,
// returned as entry + 8 + (value - low) * 3; when none matches the address of the head + 4.
NNSG2dGlyphWidth *NNS_G2dFontGetCharWidthsFromIndex(const NNSG2dFont *self, u32 value) {
    NNSG2dFontWidth *entry;
    NNSG2dFontResource *head;

    head = self->data;
    entry = head->widths;
    while (entry != NULL) {
        if (entry->first <= value && value <= entry->last) {
            return &entry->widths[value - entry->first];
        }
        entry = entry->next;
    }
    return &head->defaultEntry;
}

// NNSi_G2dFontGetLineWidth (provisional name): reads characters with the reader at +4 until a newline (0xa) or the end. Each
// character adds base plus the signed width from its range entry. outState receives the reader state on a newline and 0 at the
// end. The result is the total minus one base, or the total when it is not positive.
s32 NNSi_G2dFontGetLineWidth(const NNSG2dFont *self, s32 base, u32 state, u32 *outState) {
    u32 localState;
    s32 total;
    u32 (*reader)(u32 *);
    u32 c;
    u32 index;
    NNSG2dGlyphWidth *entry;

    reader = (u32 (*)(u32 *))self->readChar;
    localState = state;
    total = 0;
    c = reader(&localState);
    if (c != 0) {
        do {
            if (c == 0xa) {
                break;
            }
            index = NNS_G2dFontFindGlyphIndex(self, c);
            if (index == 0xffff) {
                index = self->data->defaultGlyph;
            }
            entry = NNS_G2dFontGetCharWidthsFromIndex(self, index);
            total += base + entry->advance;
            c = reader(&localState);
        } while (c != 0);
    }
    if (outState != 0) {
        *outState = (c == 0xa) ? localState : 0;
    }
    if (total > 0) {
        total -= base;
    }
    return total;
}

// NNSi_G2dFontGetTextHeight (0x020c5020): number of lines (1 plus each newline) times the line height, without the spacing
// after the last line.
s32 NNSi_G2dFontGetTextHeight(TclTextSource *source, s32 lineSpacing, const u16 *text) {
    const u16 *cursor;
    s32 lines;
    u16 (*reader)(const u16 **);
    reader = source->readChar;
    cursor = text;
    TclTextSize size = { 0, 0 }; // unused, but the original zeroes it
    u16 c;

    lines = 1;
    while ((c = reader(&cursor)) != 0) {
        if (c == '\n') {
            lines++;
        }
    }
    return lines * (lineSpacing + source->data->lineHeight) - lineSpacing;
}

// NNSi_G2dFontGetTextWidth (provisional name): the widest segment of the state, measured with NNSi_G2dFontGetLineWidth in turn
// (the out state is written back to the state each time) until the state is 0.
s32 NNSi_G2dFontGetTextWidth(const NNSG2dFont *self, s32 base, u32 state) {
    s32 widest;
    s32 width;

    widest = 0;
    if (state != 0) {
        do {
            width = NNSi_G2dFontGetLineWidth(self, base, state, &state);
            if (width > widest) {
                widest = width;
            }
        } while (state != 0);
    }
    return widest;
}

// Reader state is an opaque 32-bit cursor, as in NNSi_G2dFontGetLineWidth.
extern "C" TclTextSize NNSi_G2dFontGetTextRect(TclTextSource *source, s32 charSpacing, s32 lineSpacing, u32 state) {
    TclTextSize size = {0, 0};
    s32 lineCount;
    s32 width;

    lineCount = 1;
    if (state != 0) {
        do {
            width = NNSi_G2dFontGetLineWidth(source, charSpacing, state, &state);
            if (width > size.width)
                size.width = width;
            lineCount++;
        } while (state != 0);
    }
    size.height = (lineCount - 1) * (lineSpacing + source->data->lineHeight) - lineSpacing;
    return size;
}

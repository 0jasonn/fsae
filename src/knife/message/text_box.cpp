#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_box_api.h"

extern "C" void TextStream_ReadU16(void);
extern "C" u32 textBox_charReaderTable[];

// TextBox_SetKindHandler (provisional name): TextBox_Init-style call on the record, then the handler at textBox_charReaderTable indexed by the kind byte at +7 of the info record at +0.
void TextBox_SetKindHandler(NNSG2dFont *self, void *file) {
    NftrFont_Init(file, self);
    self->readChar = (u16 (*)(const u16 **))textBox_charReaderTable[self->data->encoding];
}

// TextBox_SetDefaultHandler (provisional name): the same record call, then the default handler TextStream_ReadU16 at +4.
void TextBox_SetDefaultHandler(NNSG2dFont *self, void *file) {
    NftrFont_Init(file, self);
    self->readChar = (u16 (*)(const u16 **))TextStream_ReadU16;
}

// TextBox_FindRange (provisional name): walks the list at +0x10 of the head record for the entry whose inclusive halfword range
// holds value and returns TextBox_LookupEntry on it; 0xffff when none matches.
u32 TextBox_FindRange(const NNSG2dFont *self, u32 value) {
    NNSG2dFontCodeMap *entry;

    entry = self->data->codeMaps;
    while (entry != NULL) {
        if (entry->first <= value && value <= entry->last) {
            return TextBox_LookupEntry(entry, value);
        }
        entry = entry->next;
    }
    return 0xffff;
}

// TextBox_FindRangeEntry (provisional name): the record of the list at +0xc of the head whose inclusive range holds value,
// returned as entry + 8 + (value - low) * 3; when none matches the address of the head + 4.
NNSG2dGlyphWidth *TextBox_FindRangeEntry(const NNSG2dFont *self, u32 value) {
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

// TextBox_MeasureSegment (provisional name): reads characters with the reader at +4 until a newline (0xa) or the end. Each
// character adds base plus the signed width from its range entry. outState receives the reader state on a newline and 0 at the
// end. The result is the total minus one base, or the total when it is not positive.
s32 TextBox_MeasureSegment(const NNSG2dFont *self, s32 base, u32 state, u32 *outState) {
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
            index = TextBox_FindRange(self, c);
            if (index == 0xffff) {
                index = self->data->defaultGlyph;
            }
            entry = TextBox_FindRangeEntry(self, index);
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


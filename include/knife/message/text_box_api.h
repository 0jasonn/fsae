#ifndef KNIFE_MESSAGE_TEXT_BOX_API_H
#define KNIFE_MESSAGE_TEXT_BOX_API_H

// Functions defined in src/engine/text_box*.cpp.

#include "engine/entity.h"
#include "knife/message/tcl_text.h"

extern "C" {
u32 TextBox_LookupTable(u8 *self);
u32 TextBox_FindRange(const NNSG2dFont *self, u32 value);
NNSG2dGlyphWidth *TextBox_FindRangeEntry(const NNSG2dFont *self, u32 value);
u32 TextBox_LookupEntry(NNSG2dFontCodeMap *entry, u32 value);
s32 TextBox_MeasureSegment(const NNSG2dFont *self, s32 base, u32 state, u32 *outState);
s32 TextBox_MeasureWidth(const NNSG2dFont *self, s32 base, u32 state);
void TextBox_SetDefaultHandler(NNSG2dFont *self, void *file);
void TextBox_SetKindHandler(NNSG2dFont *self, void *file);
BOOL NftrFont_Init(void *file, NNSG2dFont *self);
}

#endif

#ifndef KNIFE_MESSAGE_TEXT_BOX_API_H
#define KNIFE_MESSAGE_TEXT_BOX_API_H

// Functions defined in src/engine/text_box*.cpp.

#include "engine/entity.h"
#include "knife/message/tcl_text.h"

extern "C" {
u32 CharCanvas_GetObjShape(u8 *self);
u32 NNS_G2dFontFindGlyphIndex(const NNSG2dFont *self, u32 value);
NNSG2dGlyphWidth *NNS_G2dFontGetCharWidthsFromIndex(const NNSG2dFont *self, u32 value);
u32 Font_GetGlyphIndex(NNSG2dFontCodeMap *entry, u32 value);
s32 NNSi_G2dFontGetLineWidth(const NNSG2dFont *self, s32 base, u32 state, u32 *outState);
s32 NNSi_G2dFontGetTextWidth(const NNSG2dFont *self, s32 base, u32 state);
void NNS_G2dFontInitUTF16(NNSG2dFont *self, void *file);
void NNS_G2dFontInitAuto(NNSG2dFont *self, void *file);
BOOL NftrFont_Init(void *file, NNSG2dFont *self);
}

#endif

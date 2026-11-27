#ifndef KNIFE_MESSAGE_KNIFE_FONT_H
#define KNIFE_MESSAGE_KNIFE_FONT_H

#include "engine/functions.h"
#include "engine/codec.h"

// Callees of the knife font width helpers (dsd names where the function has no name yet).
extern "C" {
s32 TextBox_MeasureWidth(void *self, s32 length, u8 *buf);

s32 knife_GetFontStrWidth_04c34c(const char *text, s32 length);
u32 knife_GetFontStrWidth_04c2e0(s32 index, u8 flag, void *tokenizer);
}

#endif

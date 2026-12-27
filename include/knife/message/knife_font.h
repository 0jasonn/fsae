#ifndef KNIFE_MESSAGE_KNIFE_FONT_H
#define KNIFE_MESSAGE_KNIFE_FONT_H

#include "engine/functions.h"
#include "engine/codec.h"
#include "knife/message/text_box_api.h"

// Functions the knife font width helpers call.
extern "C" {
s32 knife_GetFontStrWidth_04c34c(const char *text, s32 length);
u32 knife_GetFontStrWidth_04c2e0(s32 index, u8 flag, void *tokenizer);
}

#endif

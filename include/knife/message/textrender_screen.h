#ifndef KNIFE_MESSAGE_TEXTRENDER_SCREEN_H
#define KNIFE_MESSAGE_TEXTRENDER_SCREEN_H

#include "engine/entity.h"

namespace Knife { namespace Message { class TextRenderer; } }

extern "C" {
void *Knife_Message_TextRenderer_getScreenBuffer(Knife::Message::TextRenderer *self, s32 isMain, s32 index);
s32 Knife_Message_TextRenderer_getScreenWidth(s32 isMain, s32 index);
u32 Knife_Message_TextRenderer_getTableValue(s32 table, s32 index);
}

#endif

#ifndef KNIFE_MESSAGE_TEXTRENDER_2_H
#define KNIFE_MESSAGE_TEXTRENDER_2_H

#include "types.h"
#include "knife/message/message_classes.h"
#include "knife/message/wstr.h"

extern "C" {
void *Knife_Message_getCESObject_021770b4(void);
void Knife_Message_TextRenderer_getPlayerName(Knife::Message::TextRenderer *self, s32 index, Knife::Message::Text *out);
}

extern const u16 textRenderer_emptyText[]; // empty string

#endif

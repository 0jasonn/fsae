#ifndef KNIFE_MESSAGE_TEXTRENDER_SETTERS_API_H
#define KNIFE_MESSAGE_TEXTRENDER_SETTERS_API_H

// Functions defined in src/game/textrender_setters_e*.cpp.

#include "engine/entity.h"
#include "knife/message/message_classes.h"
#include "knife/message/rendertarget.h"

extern "C" {
void Knife_Message_TextRenderer_setField50_54(Knife::Message::RenderTarget *self, s32 x, s32 y);
void Knife_Message_TextRenderer_setField58(Knife::Message::RenderTarget *self, s32 priority);
void Knife_Message_TextRenderer_setField64(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
void Knife_Message_TextRenderer_setField68(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
}

#endif

#ifndef KNIFE_MESSAGE_INITRT_H
#define KNIFE_MESSAGE_INITRT_H

#include "knife/message/rtinfo.h"
#include "knife/message/message_classes.h"

namespace Knife {
namespace Message {

s32 i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language);

}
}

extern "C" {
void Knife_Message_TextRenderer_setField50_54(Knife::Message::RenderTarget *self, s32 a, s32 b);
void Knife_Message_TextRenderer_setField58(Knife::Message::RenderTarget *self, s32 value);
s32 Knife_Message_i_IsExText(u32 textId);
}

#endif

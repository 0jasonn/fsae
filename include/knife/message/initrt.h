#ifndef KNIFE_MESSAGE_INITRT_H
#define KNIFE_MESSAGE_INITRT_H

#include "knife/message/rtinfo.h"
#include "knife/message/message_classes.h"
#include "knife/message/textrender_setters_api.h"

namespace Knife {
namespace Message {

s32 i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language);

}
}

extern "C" {
s32 Knife_Message_i_IsExText(u32 textId);
}

#endif

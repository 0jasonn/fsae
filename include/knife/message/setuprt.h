#ifndef KNIFE_MESSAGE_SETUPRT_H
#define KNIFE_MESSAGE_SETUPRT_H

#include "knife/message/rtinfo.h"
#include "knife/message/pictogram.h"
#include "engine/gz_memory.h"
#include "knife/message/message_classes.h"

namespace Knife {
namespace Message {

s32 i_InitRenderTarget(int index, RenderTarget *target, const TextRenderSceneInfo *info, Language language);
s32 SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter);

}
}

extern Knife::Message::PictogramRenderer subPictogramRenderer;

void Knife_Message_CleanupTextRenderer(void); // C++ linkage

#endif

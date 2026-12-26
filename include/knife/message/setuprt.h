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

// The two OAM buffers of the pictogram renderers (main and sub), rodata pointers
typedef struct PictOamPair {
    GXOamAttr *main;
    GXOamAttr *sub;
} PictOamPair;
extern const PictOamPair textRender_pictogramOamBuffers;

extern Knife::Message::PictogramRenderer subPictogramRenderer;

void Knife_Message_CleanupTextRenderer(void); // C++ linkage

extern "C" {
void Knife_Message_TextRenderer_setField64(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
void Knife_Message_TextRenderer_setField68(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
}

#endif

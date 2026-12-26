#ifndef KNIFE_MESSAGE_SETUPRT_H
#define KNIFE_MESSAGE_SETUPRT_H

#include "knife/message/rtinfo.h"
#include "knife/message/pictogram.h"
#include "engine/gz_memory.h"

namespace Knife {
namespace Message {

// Text renderer (see knife/message/textrender.h for the full layout): the fields set by SetupTextRenderer
class TextRenderer {
public:
    BOOL initialize(u32 poolSize);
    void setScreenBuffer(void *buffer, bool isObj, s32 index);

    u8 unk_00[0x50];
    s32 sceneArgs[4];  // 0x50
    u8 unk_60[0x98 - 0x60];
    s32 charSpacing;
    s32 lineSpacing;
};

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

extern Knife::Message::TextRenderer messageTextRenderer;
extern Knife::Message::PictogramRenderer subPictogramRenderer;

void Knife_Message_CleanupTextRenderer(void); // C++ linkage

extern "C" {
void Knife_Message_TextRenderer_setField64(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
void Knife_Message_TextRenderer_setField68(Knife::Message::TextRenderer *self, Knife::Message::PictogramRenderer *renderer);
}

#endif

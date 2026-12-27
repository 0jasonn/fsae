#ifndef KNIFE_MESSAGE_RENDERTARGET_API_H
#define KNIFE_MESSAGE_RENDERTARGET_API_H

// RenderTarget state and OBJ count helpers.

#include "engine/entity.h"

namespace Knife {
namespace Message {
class RenderTarget;
class TextRenderer;
}
}

extern "C" {
void *Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4(void *self);
void *Knife_Message_RenderTarget_dtor_RenderTarget_0a3160(void *self);
void Knife_Message_destroyPictogramRenderers(void);
void Knife_Message_RenderTarget_finalize(void *self);  // 0x020a4e8c
s32 CharCanvas_CalcObjCount(s32 width, s32 height);
}

// Draws message target index again, with up to four arguments (textrender_scene.cpp); returns 0 when there is nothing to draw.
extern "C" s32 Knife_Message_RedrawText(s32 index, const s32 *args);

// Stores an explicit token list and count, then analyzes (textrenderer.cpp)
extern "C" s32 Knife_Message_TextRenderer_setTokenListAndAnalyze(Knife::Message::TextRenderer *self, const Knife::Message::RenderTarget *target, void **list, s32 count);

extern u8 Knife_Message_RenderTarget_vtable[]; // vtable of RenderTarget (PictogramRenderer uses it too)

#endif

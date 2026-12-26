#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender.h"
#include "knife/message/pictogram.h"
#include "knife/message/pictogram_init.h"
#include "knife/message/pictogram_noop_api.h"
#include "knife/message/rendertarget_api.h"
using Knife::Message::Knife_Message_TextRenderer_TextRenderer;
using Knife::Message::Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80;
void Frame_LoopC7b8(void *, s32, u32, void *, void *);
extern Knife::Message::TextRenderer messageTextRenderer;
extern "C" ChainNode messageTextRenderer_dtorNode;
extern "C" ChainNode pictogramRenderers_dtorNode;
extern "C" void __sinit_020df3e0(void) {
    Knife_Message_TextRenderer_TextRenderer(&messageTextRenderer);
    Chain_Push((u32)&messageTextRenderer, (u32)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &messageTextRenderer_dtorNode);
    Frame_LoopC7b8(&mainPictogramRenderer, 2, sizeof(Knife::Message::PictogramRenderer), (void *)Knife_Message_PictogramRenderer_initGlobal, (void *)Knife_Message_PictogramRenderer_noop);
    Chain_Push(0, (u32)Knife_Message_i_FinalizeRenderTargets, &pictogramRenderers_dtorNode);
}
#pragma section init end

#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender_lifecycle.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/staffroll.h"
using Knife::Message::Knife_Message_TextRenderer_TextRenderer;
using Knife::Message::Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80;
void Frame_LoopC7b8(void *, s32, u32, void *, void *);
void subTask_staffroll_destroyRenderTargets(void);
extern "C" void *Knife_Message_TextTokenizer_ctor_08e3b4(void *);
extern "C" void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8(void *);
extern u8 staffRollTextTokenizer[];
extern "C" ChainNode staffRollRenderTargets_dtorNode;
extern "C" ChainNode staffRollTextRenderer_dtorNode;
extern "C" ChainNode staffRollTextTokenizer_dtorNode;
extern "C" void __sinit_020df470(void) {
    Frame_LoopC7b8(staffRollRenderTargets, 0x10, 0x68, (void *)Knife_Message_RenderTarget_RenderTarget, (void *)Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4);
    Chain_Push(0, (u32)subTask_staffroll_destroyRenderTargets, &staffRollRenderTargets_dtorNode);
    Knife_Message_TextRenderer_TextRenderer(staffRollTextRenderer);
    Chain_Push((u32)staffRollTextRenderer, (u32)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &staffRollTextRenderer_dtorNode);
    Knife_Message_TextTokenizer_ctor_08e3b4(staffRollTextTokenizer);
    Chain_Push((u32)staffRollTextTokenizer, (u32)Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8, &staffRollTextTokenizer_dtorNode);
}
#pragma section init end

#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender_lifecycle.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/staffroll.h"
#include "sdk/runtime/cxx_exception.h"
using Knife::Message::Knife_Message_TextRenderer_TextRenderer;
using Knife::Message::Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80;
void subTask_staffroll_destroyRenderTargets(void);
extern "C" void *Knife_Message_TextTokenizer_ctor_08e3b4(void *);
extern "C" void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8(void *);
extern u8 staffRollTextTokenizer[];
extern "C" ChainNode staffRollRenderTargets_dtorNode;
extern "C" ChainNode staffRollTextRenderer_dtorNode;
extern "C" ChainNode staffRollTextTokenizer_dtorNode;
// Static initialiser of the staff roll: constructs its 16 render targets, its text renderer and its tokenizer and
// registers their destructors.
extern "C" void __sinit_020df470(void) {
    __cxa_vec_ctor(staffRollRenderTargets, 0x10, sizeof(Knife::Message::RenderTarget), (void *)Knife_Message_RenderTarget_RenderTarget, (void *)Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4);
    __register_global_object(0, (void *)subTask_staffroll_destroyRenderTargets, &staffRollRenderTargets_dtorNode);
    Knife_Message_TextRenderer_TextRenderer(&staffRollTextRenderer);
    __register_global_object((void *)&staffRollTextRenderer, (void *)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &staffRollTextRenderer_dtorNode);
    Knife_Message_TextTokenizer_ctor_08e3b4(staffRollTextTokenizer);
    __register_global_object((void *)staffRollTextTokenizer, (void *)Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8, &staffRollTextTokenizer_dtorNode);
}
#pragma section init end

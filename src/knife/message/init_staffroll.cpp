#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender_lifecycle.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/staffroll.h"
#include "sdk/runtime/cxx_exception.h"
void subTask_staffroll_destroyRenderTargets(void);
extern u8 staffRollTextTokenizer[];
extern "C" ChainNode staffRollRenderTargets_dtorNode;
extern "C" ChainNode staffRollTextRenderer_dtorNode;
extern "C" ChainNode staffRollTextTokenizer_dtorNode;
// Static initialiser of the staff roll: constructs its 16 render targets, its text renderer and its tokenizer and
// registers their destructors.
extern "C" void __sinit_020df470(void) {
    __cxa_vec_ctor(staffRollRenderTargets, 0x10, sizeof(Knife::Message::RenderTarget), (void *)_ZN5Knife7Message12RenderTargetC1Ev, (void *)_ZN5Knife7Message12RenderTargetD1Ev);
    __register_global_object(0, (void *)subTask_staffroll_destroyRenderTargets, &staffRollRenderTargets_dtorNode);
    _ZN5Knife7Message12TextRendererC1Ev(&staffRollTextRenderer);
    __register_global_object((void *)&staffRollTextRenderer, (void *)_ZN5Knife7Message12TextRendererD1Ev, &staffRollTextRenderer_dtorNode);
    _ZN5Knife7Message13TextTokenizerC1Ev(staffRollTextTokenizer);
    __register_global_object((void *)staffRollTextTokenizer, (void *)_ZN5Knife7Message13TextTokenizerD1Ev, &staffRollTextTokenizer_dtorNode);
}
#pragma section init end

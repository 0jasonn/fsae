#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender_lifecycle.h"
#include "knife/message/textrender.h"
#include "knife/message/pictogram.h"
#include "knife/message/rendertarget_api.h"
#include "sdk/runtime/cxx_exception.h"
extern "C" ChainNode messageTextRenderer_dtorNode;
extern "C" ChainNode pictogramRenderers_dtorNode;
// Static initialiser: constructs the message text renderer and the two pictogram renderers and registers their
// destructors.
extern "C" void __sinit_020df3e0(void) {
    _ZN5Knife7Message12TextRendererC1Ev(&messageTextRenderer);
    __register_global_object((void *)&messageTextRenderer, (void *)_ZN5Knife7Message12TextRendererD1Ev, &messageTextRenderer_dtorNode);
    __cxa_vec_ctor(&mainPictogramRenderer, 2, sizeof(Knife::Message::PictogramRenderer), (void *)_ZN5Knife7Message17PictogramRendererC1Ev, (void *)_ZN5Knife7Message17PictogramRendererD1Ev);
    __register_global_object(0, (void *)Knife_Message_destroyPictogramRenderers, &pictogramRenderers_dtorNode);
}
#pragma section init end

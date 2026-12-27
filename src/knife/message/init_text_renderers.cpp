#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender.h"
#include "knife/message/pictogram.h"
#include "knife/message/pictogram_init.h"
#include "knife/message/pictogram_noop_api.h"
#include "knife/message/rendertarget_api.h"
#include "sdk/runtime/cxx_exception.h"
using Knife::Message::Knife_Message_TextRenderer_TextRenderer;
using Knife::Message::Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80;
extern "C" ChainNode messageTextRenderer_dtorNode;
extern "C" ChainNode pictogramRenderers_dtorNode;
// Static initialiser: constructs the message text renderer and the two pictogram renderers and registers their
// destructors.
extern "C" void __sinit_020df3e0(void) {
    Knife_Message_TextRenderer_TextRenderer(&messageTextRenderer);
    __register_global_object((void *)&messageTextRenderer, (void *)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &messageTextRenderer_dtorNode);
    __cxa_vec_ctor(&mainPictogramRenderer, 2, sizeof(Knife::Message::PictogramRenderer), (void *)Knife_Message_PictogramRenderer_initGlobal, (void *)Knife_Message_PictogramRenderer_noop);
    __register_global_object(0, (void *)Knife_Message_destroyPictogramRenderers, &pictogramRenderers_dtorNode);
}
#pragma section init end

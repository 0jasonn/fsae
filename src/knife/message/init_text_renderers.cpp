#pragma define_section init ".init" RX
#pragma section init begin
#include "engine/chain.h"
#include "knife/message/textrender.h"
#include "knife/message/pictogram.h"
#include "knife/message/pictogram_init.h"
#include "knife/message/pictogram_noop_api.h"
#include "knife/message/rendertarget_api.h"
void Frame_LoopC7b8(void *, s32, u32, void *, void *);
extern Knife::Message::TextRenderer data_0217d594;
extern Knife::Message::PictogramRenderer data_0217d650;
extern "C" ChainNode data_0217d588;
extern "C" ChainNode data_0217d57c;
extern "C" void *Knife_Message_TextRenderer_TextRenderer(void *);
extern "C" void *Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80(void *);
extern "C" void __sinit_020df3e0(void) {
    Knife_Message_TextRenderer_TextRenderer(&data_0217d594);
    Chain_Push((u32)&data_0217d594, (u32)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &data_0217d588);
    Frame_LoopC7b8(&data_0217d650, 2, sizeof(Knife::Message::PictogramRenderer), (void *)Knife_Message_PictogramRenderer_initGlobal, (void *)Knife_Message_PictogramRenderer_noop);
    Chain_Push(0, (u32)Knife_Message_i_FinalizeRenderTargets, &data_0217d57c);
}
#pragma section init end

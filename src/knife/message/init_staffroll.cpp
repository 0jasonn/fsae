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
void subTask_staffroll_setupObj(void);
extern "C" void *Knife_Message_TextTokenizer_ctor_08e3b4(void *);
extern "C" void *Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8(void *);
extern u8 data_02180de8[];
extern "C" ChainNode data_02180dd0;
extern "C" ChainNode data_02180ddc;
extern "C" ChainNode data_02180dc4;
extern "C" void __sinit_020df470(void) {
    Frame_LoopC7b8(data_02180fe0, 0x10, 0x68, (void *)Knife_Message_PictogramRenderer_PictogramRenderer, (void *)Knife_Message_RenderTarget_dtor_RenderTarget_0a2dd4);
    Chain_Push(0, (u32)subTask_staffroll_setupObj, &data_02180dd0);
    Knife_Message_TextRenderer_TextRenderer(data_02180e24);
    Chain_Push((u32)data_02180e24, (u32)Knife_Message_TextRenderer_dtor_TextRenderer_0a4f80, &data_02180ddc);
    Knife_Message_TextTokenizer_ctor_08e3b4(data_02180de8);
    Chain_Push((u32)data_02180de8, (u32)Knife_Message_TextTokenizer_dtor_TextTokenizer_08e3f8, &data_02180dc4);
}
#pragma section init end

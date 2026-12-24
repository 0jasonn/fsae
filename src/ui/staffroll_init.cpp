#include "knife/message/rendertarget.h"
#include "knife/message/staffroll.h"
#include "knife/app/knife_app.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/vram_group.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"

// subTask_staffroll_init (0x020adcfc): sets up the staff roll screen. Sub screen graphics mode, VRAM banks and BG
// priorities, cleared BG0/BG1 maps, sixteen text row targets rendered empty, the tokenizer pool of the app, the
// object info and the resource callback.
void subTask_staffroll_init(void) {
    u8 screen[0x800];
    s32 i;
    u8 *app;
    void *pool;

    GXS_SetGraphicsMode(0);
    Vram_SetBankGroupA(4);
    Vram_SetBankGroupB(0x80);
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 4;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x40c;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
    subTaskSetBG3Offset_reset();
    *(s32 *)(((u8 *)&data_0217d23c) + 0xfc) = 0;
    *(s32 *)(((u8 *)&data_0217d23c) + 0x100) = 0;
    *(s32 *)(((u8 *)&data_0217d23c) + 0x104) = 0x1f;
    *(s32 *)(((u8 *)&data_0217d23c) + 0x108) = 0x1f;
    MI_CpuFill(screen, 0, 0x800);
    DC_FlushRange(screen, 0x800);
    BgScr_CopyBG0(screen, 0, 0x800);
    BgScr_CopyBG1(screen, 0, 0x800);
    MI_WaitDma(OamRing_dmaNo);
    subTask_setupBuffer(0);
    ((Knife::Message::TextRenderer *)data_02180e24)->initialize(0x400);
    ((Knife::Message::TextRenderer *)data_02180e24)->unk_98 = 0;
    ((Knife::Message::TextRenderer *)data_02180e24)->unk_9c = 0;
    for (i = 0; i < 0x10; i++) {
        ((Knife::Message::RenderTarget *)data_02180fe0)[i].initialize_forBG(
            0, 0, 1, i << 6, 0, i * 2, 0x20, 2, i, (const Knife::Message::PaletteSetting *)data_021250c8);
        ((Knife::Message::TextRenderer *)data_02180e24)->renderText(&((Knife::Message::RenderTarget *)data_02180fe0)[i], data_021250d0);
    }
    app = (u8 *)KnifeApp_getInstance();
    data_02180da8.appField5c = *(s32 *)(app + 0x5c);
    data_02180da8.appField58 = *(s32 *)(app + 0x58);
    pool = func_0208e148(0x8000);
    ((Knife::Message::TextTokenizer *)(app + 0x44))->changeMemoryPool(pool, 0x8000);
    ((Knife::Message::TextTokenizer *)(app + 0x44))->tokenize(0xbb9, (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()), 0);
    data_02180da8.tokenIndex = 0;
    subTask_init_obj(0x2b, 0x2a, -1, -1);
    Knife_Message_setPendingPtr(4);
    app = (u8 *)KnifeApp_getInstance();
    *(s32 *)(app + 0x10) = 0;
    *(s32 *)(app + 0x14) = 0;
    *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1200;
    data_02180da8.pending = 1;
    data_02180da8.ready = 1;
    data_02180da8.finale = 0;
    data_02180da8.started = 0;
    *(s32 *)(((u8 *)&data_0217d23c) + 0xf8) = 0;
    func_02082c54((void *)subtask_resourceCtrlCallback);
}

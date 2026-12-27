#include "engine/functions.h"
#include "global.h"
#include "knife/app/twl.h"
#include "sdk/gx/vram_group.h"
#include "sdk/gx/gx_vramcnt.h"
#include "knife/comm/knife_comm_icon.h"

// TWL boot code, 0x020828b8 to 0x020829d8.
//   BeforeTask (0x020828b8): moves the pending flag of frameCounter into its second byte and clears the first.
//   twlInitVRAM (0x020828d4): clears the VRAM and palette areas.
//   twlInitAgb (0x0208294c): sets the graphics mode and the display control bit.
//   twlInitSubDisplay (0x02082994): sets up the sub display and the KnifeApp settings block.

#include "engine/frame_counter.h"
#include "knife/app/knife_app.h"

// BeforeTask (0x020828b8)
void BeforeTask(void) {
    frameCounter.playersBoundPrev = frameCounter.playersBound;
    frameCounter.playersBound = 0;
}

// twlInitVRAM (0x020828d4)
void twlInitVRAM(void) {
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x6800000, 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)0x7000000, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000000, 0x400);
    MIi_CpuClearFast(0xc0, (void *)0x7000400, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000400, 0x400);
}

// twlInitAgb (0x0208294c)
void twlInitAgb(void) {
    u32 control;

    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetGraphicsMode(1, 0, 0);
    control = *(volatile u32 *)0x4000000;
    *(volatile u32 *)0x4000000 = (control & 0xffcfffef) | 0x10;
}

// twlInitSubDisplay (0x02082994)
void twlInitSubDisplay(void) {
    KnifeApp *app;

    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    app = KnifeApp_getInstance();
    Knife_Comm_WirelessIcon_initialize_16x16_ColorMode(&app->wirelessIcon, 1, 0xf);
    app->wirelessIcon.visible = 1;
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
}

#include "engine/functions.h"
#include "global.h"
#include "knife/app/twl.h"
#include "sdk/gx/vram_group.h"
#include "sdk/gx/gx_vramcnt.h"
#include "knife/comm/knife_comm_icon.h"

#include "engine/frame_counter.h"
#include "knife/app/knife_app.h"

// TWL boot code: clearing of VRAM and palettes and the set-up of the two displays.

// Moves frameCounter.playersBound to playersBoundPrev and clears it.
void BeforeTask(void) {
    frameCounter.playersBoundPrev = frameCounter.playersBound;
    frameCounter.playersBound = 0;
}

// Clears VRAM, both OAMs (with 0xc0) and both palettes.
void twlInitVRAM(void) {
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x6800000, 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)0x7000000, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000000, 0x400);
    MIi_CpuClearFast(0xc0, (void *)0x7000400, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000400, 0x400);
}

// Gives BG and OBJ their VRAM banks, sets the graphics mode and the OBJ mapping bits of the main display.
void twlInitAgb(void) {
    u32 control;

    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetGraphicsMode(1, 0, 0);
    control = *(volatile u32 *)0x4000000;
    *(volatile u32 *)0x4000000 = (control & 0xffcfffef) | 0x10;
}

// Gives the sub BG and OBJ their VRAM banks and sets up the wireless icon of the application object.
void twlInitSubDisplay(void) {
    KnifeApp *app;

    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    app = KnifeApp_getInstance();
    app->wirelessIcon.initialize_16x16_ColorMode(Knife::Comm::WirelessIcon::ColorType_1, 0xf);
    app->wirelessIcon.visible = 1;
    app->wirelessIcon.x = 0;
    app->wirelessIcon.y = 0;
}

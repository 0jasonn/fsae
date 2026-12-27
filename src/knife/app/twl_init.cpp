#include "engine/functions.h"
#include "global.h"
#include "engine/irq.h"
#include "knife/app/twl.h"
#include "sdk/fx/stub_empty.h"
#include "sdk/gx/gx.h"
#include "sdk/os/os_terminate.h"
#include "sdk/tp/tp.h"
#include "knife/app/knife_manual.h"

// Start-up of the system: OS and graphics with the displays off, extended hardware settings, touch panel calibration,
// VBlank interrupt, video memory, sub screen and the exit callback.
void twlInit(void) {
    OS_Init();
    Stub_EmptyB();
    GX_Init();
    GX_DispOff();
    *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
    *(u32 *)0x04004008 = *(u32 *)0x04004008 | 0x80;
    *(u32 *)0x02fffdf0 = *(u32 *)0x02fffdf0 | 0x80;
    *(u32 *)0x04004008 = (((*(u32 *)0x04004008) | 0x10) & ~0x8) | 0x7;
    TP_Init();
    if (TP_GetUserInfo(&tpCalibrateParam) == 0) {
        OS_Terminate();
    }
    TP_SetCalibrateParam(&tpCalibrateParam);
    Irq_InitVBlank();
    twlInitVRAM();
    twlInitAgb();
    twlInitSubDisplay();
    twlState[3] = (u32)knifeExitCallback;
    twlState[4] = 0x64;
    func_0218a804(&data_02171e2c);
    twlState[1] = 0;
    *(u8 *)&twlState[2] = 0;
}

#include "engine/functions.h"
#include "global.h"
#include "engine/irq.h"
#include "knife/app/twl.h"
#include "sdk/fx/stub_empty.h"
#include "sdk/gx/gx.h"
#include "sdk/os/os_terminate.h"
#include "sdk/tp/tp.h"
#include "knife/app/knife_manual.h"


// twlInit (0x020829d8)
void twlInit(void) {
    Os_InitCommonWrap();
    Stub_EmptyB();
    GX_Init();
    GX_DispOff();
    *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
    *(u32 *)0x04004008 = *(u32 *)0x04004008 | 0x80;
    *(u32 *)0x02fffdf0 = *(u32 *)0x02fffdf0 | 0x80;
    *(u32 *)0x04004008 = (((*(u32 *)0x04004008) | 0x10) & ~0x8) | 0x7;
    TP_Init();
    if (TP_GetUserInfo(&data_0212c57c) == 0) {
        OS_Terminate();
    }
    TP_SetCalibrateParam(&data_0212c57c);
    Irq_InitVBlank();
    twlInitVRAM();
    twlInitAgb();
    twlInitSubDisplay();
    data_02171e20[3] = (u32)knifeExitCallback;
    data_02171e20[4] = 0x64;
    func_0218a804(&data_02171e2c);
    data_02171e20[1] = 0;
    *(u8 *)&data_02171e20[2] = 0;
}

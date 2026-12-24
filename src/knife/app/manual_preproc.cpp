#include "knife/app/knife_manual.h"
#include "knife/app/knife_power.h"
#include "knife/message/text_box_api.h"
#include "engine/res_chunk_a_api.h"
#include "engine/sound/m4a.h"
#include "game/eff.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/os_irq.h"
#include "sdk/gx/gx.h"
#include "engine/screen_globals.h"

namespace Knife {
s32 i_preprocManual(void) {
    MI_CpuFill8(&data_0218704c, 0, 0x40);
    data_0218704c.flag3c = 1;
    ObjRes_Init(data_02187050, *(u32 *)KnifeApp_getInstance(), 0x20);
    ((PowerManager *)Knife_GetPowerManager())->lockSleep();
    GX_DispOff();
    *(volatile u32 *)0x04001000 &= ~0x10000;
    data_0212c524 = 0;
    *(u32 *)(((u8 *)&data_0217d23c) + 0xf8) = 0;
    GXx_SetMasterBrightness_((void *)0x0400006c, 0);
    GXx_SetMasterBrightness_((void *)0x0400106c, 0);
    OS_SetIrqFunction(1, i_VBlankIntr_OnManual);
    OS_SetIrqFunction(4, Knife_IrqStub);
    if (!func_02187478()) {
        i_postprocManual();
        return 0;
    }
    data_0218704c.block14 = (void *)Knife_CheckIndexed(func_02187538());
    if (!func_02187558(data_0218704c.block14)) {
        i_postprocManual();
        return 0;
    }
    for (s32 i = 0; i < 3; ++i) {
        data_0218704c.blocks[i] = (void *)Knife_CheckIndexed(func_021875f4(i));
        if (!data_0218704c.blocks[i]) {
            i_postprocManual();
            return 0;
        }
        func_02187634(i, data_0218704c.blocks[i]);
        TextBox_SetKindHandler(data_02187070 + i * 8, (u8 *)data_0218704c.blocks[i]);
    }
    m4aEnterManual();
    return 1;
}
}

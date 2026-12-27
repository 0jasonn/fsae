// The manual: entry and exit of the electronic manual viewer, its library setup, memory functions and VBlank
// handler.

#include "engine/functions.h"
#include "global.h"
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
#include "knife/app/knife_app.h"
#include "engine/disp_reset.h"
#include "engine/heap_vcall.h"
#include "engine/palette_buff.h"
#include "engine/irq.h"
#include "sdk/gx/vram_group.h"
#include "sdk/os/cp_context.h"
#include "sdk/tp/tp.h"
#include "sdk/os/os_irq_state.h"
#include "knife/comm/knife_comm_icon.h"

extern "C" void Knife_RunMenuWrapper(void);
extern "C" void Knife_ForwardMenuWrapper(void);

namespace Knife {

// Knife::runManual() (0x020c7c10): runs the manual mode. Returns 0 when the preprocessing fails.
s32 runManual(void) {
    if (i_preprocManual() == 0) {
        return 0;
    }
    i_initM2dLibrary();
    Knife_RunMenuWrapper();
    Knife_ForwardMenuWrapper();
    i_postprocManual();
    return 1;
}

}

// Knife_GetManualFlag (0x020c7c3c): the flag byte at +0x3c of the manual object
u8 Knife_GetManualFlag(void) {
    return knifeManual.flag3c;
}

namespace Knife {

// Prepares the manual: clears knifeManual, makes its heap, locks sleep, blanks the screens, sets its interrupt handlers
// and loads its data and fonts. Returns 0 on failure.
s32 i_preprocManual(void) {
    MI_CpuFill8(&knifeManual, 0, 0x40);
    knifeManual.flag3c = 1;
    NNS_FndInitAllocatorForSDKHeap(knifeManual.heap, (u32)KnifeApp_getInstance()->heap, 0x20);
    ((PowerManager *)Knife_GetPowerManager())->lockSleep();
    GX_DispOff();
    *(volatile u32 *)0x04001000 &= ~0x10000;
    mainMasterBrightness = 0;
    screenFlags.brightness = 0;
    GXx_SetMasterBrightness_((void *)0x0400006c, 0);
    GXx_SetMasterBrightness_((void *)0x0400106c, 0);
    OS_SetIrqFunction(1, i_VBlankIntr_OnManual);
    OS_SetIrqFunction(4, Knife_IrqStub);
    if (!func_02187478()) {
        i_postprocManual();
        return 0;
    }
    knifeManual.block14 = (void *)Knife_i_allocate(func_02187538());
    if (!func_02187558(knifeManual.block14)) {
        i_postprocManual();
        return 0;
    }
    for (s32 i = 0; i < 3; ++i) {
        knifeManual.blocks[i] = (void *)Knife_i_allocate(func_021875f4(i));
        if (!knifeManual.blocks[i]) {
            i_postprocManual();
            return 0;
        }
        func_02187634(i, knifeManual.blocks[i]);
        NNS_G2dFontInitAuto(&data_02187070[i], knifeManual.blocks[i]);
    }
    m4aEnterManual();
    return 1;
}
}

extern u8 knifeManualResourceName[];

// 21-byte configuration block copied from rodata (knifeManualM2dConfig) into a local of i_initM2dLibrary
typedef struct KnifeM2dConfig {
    u8 bytes[21];
} KnifeM2dConfig;

extern const KnifeM2dConfig knifeManualM2dConfig;

namespace Knife {

// Knife::i_initM2dLibrary() (0x020c7da0): copies the configuration block, builds three slot pointers into
// data_02187070 (8 bytes apart) and passes them with the manual object to the library setup
void i_initM2dLibrary(void) {
    void *slots[3];
    KnifeM2dConfig config;
    s32 i;

    config = knifeManualM2dConfig;
    for (i = 0; i < 3; i++) {
        slots[i] = knifeManual.unk_24 + i * 8;
    }
    Menu_CreateEntryDefault(&knifeManual, &knifeManual.heap, &config, knifeManualResourceName, slots);
}

}

// Knife_RunMenuWrapper (0x020c7e28): runs the menu wrapper of the manual mode
void Knife_RunMenuWrapper(void) {
    Menu_RunFromWrapper((MenuWrapper *)&knifeManual);
}

// Knife_ForwardMenuWrapper (0x020c7e3c): forwards the manual wrapper to Menu_ReleaseWrapper
void Knife_ForwardMenuWrapper(void) {
    Menu_ReleaseWrapper((MenuWrapper *)&knifeManual, &knifeManual.heap);
}

namespace Knife {

// Knife::i_postprocManual() (0x020c7e58): frees the three blocks and the single block of the manual object, then
// restores the graphics settings, clears the object and unlocks the sleep state
void i_postprocManual(void) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (knifeManual.blocks[i] != 0) {
            i_deallocate(knifeManual.blocks[i]);
            knifeManual.blocks[i] = 0;
        }
    }
    if (knifeManual.block14 != 0) {
        i_deallocate(knifeManual.block14);
        knifeManual.block14 = 0;
    }
    m4aEnterManualAlias();
    i_restoreGfxSettings();
    MI_CpuFill8(&knifeManual, 0, 0x40);
    ((PowerManager *)Knife_GetPowerManager())->unlockSleep();
}

// Knife::i_restoreGfxSettings() (0x020c7ed4): resets the display and the VRAM banks, sets up the touch panel, the
// wireless icon and the task state, and clears the menu state bytes of the application object
void i_restoreGfxSettings(void) {
    KnifeApp *app;

    GX_Init();
    GX_DispOff();
    *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x06800000, 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)0x07000000, 0x400);
    MIi_CpuClearFast(0, (void *)0x05000000, 0x400);
    MIi_CpuClearFast(0xc0, (void *)0x07000400, 0x400);
    MIi_CpuClearFast(0, (void *)0x05000400, 0x400);
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetGraphicsMode(1, 0, 0);
    *(u32 *)0x04000000 = (*(u32 *)0x04000000 & 0xffcfffef) | 0x10;
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    TP_Init();
    if (TP_GetUserInfo(&tpCalibrateParam) == 0) {
        OS_Terminate();
    }
    TP_SetCalibrateParam(&tpCalibrateParam);
    app = KnifeApp_getInstance();
    Knife_Comm_WirelessIcon_initialize_16x16_ColorMode(&app->wirelessIcon, 1, 0xf);
    app->wirelessIcon.visible = 1;
    app->wirelessIcon.x = 0;
    app->wirelessIcon.charNo = 0;
    Irq_InitVBlank();
    mainMasterBrightness = 0;
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    ComInitState();
    Task_Chain(7);
    subTask_game_start_reload();
    ChangeSubTask(3);
    taskSubStep = 1;
}

}

// Knife_i_allocate (0x020c806c): the index is clamped to at least 1 and passed to NNS_FndAllocFromAllocator on &knifeManual.heap
s32 Knife_i_allocate(s32 a) {
    s32 id;
    s32 r;

    id = a;
    if (id <= 0) {
        id = 1;
    }
    r = (s32)NNS_FndAllocFromAllocator(&knifeManual.heap, id);
    if (r == 0) {
        return 0;
    }
    return r;
}

namespace Knife {

// Knife::i_deallocate(void*) (0x020c8094): frees a block through the heap at &knifeManual.heap
void i_deallocate(void *block) {
    if (block != 0) {
        NNS_FndFreeToAllocator(&knifeManual.heap, block);
    }
}

// Knife::i_VBlankIntr_OnManual() (0x020c80b0): saves the context, sets bit 0 of the register at 0x02fe3ff8,
// restores the context and waits until the divider is idle
void i_VBlankIntr_OnManual(void) {
    u8 context[0x1c];

    u32 base;

    CP_SaveContext(context);
    base = (u32)&SDK_AUTOLOAD_DTCM_START;
    base += 0x3000;
    *(u32 *)(base + 0xff8) |= 1;
    CPi_RestoreContext(context);
    while (*(volatile u16 *)0x04000280 & 0x8000) {
    }
}

}

// Knife_IrqStub (0x020c8100): empty interrupt stub
void Knife_IrqStub(void) {
}

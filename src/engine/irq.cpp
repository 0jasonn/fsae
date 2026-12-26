#include "engine/functions.h"
#include "game/warp.h"
#include "game/time_bonus.h"
#include "global.h"
#include "engine/irq.h"
#include "engine/vblank.h"
#include "sdk/os/cp_context.h"
#include "sdk/mi/mi_dma.h"
#include "engine/entity.h"
#include "engine/vblank_request.h"
#include "sdk/gx/gx.h"
#include "engine/obj_list.h"

// Module irq: LoadTokiWave, UnlockTokiWave, Irq_InitVBlank, VBlankIntr, VCountIntr, VCountIntr2, Irq_Bit7Handler,
// initializeVirtualScreenData, finalizeVirtualScreenData, refreshVirtualScreenData, Entity_RunAction.

// Hardware registers (volatile 16-bit I/O)
typedef volatile u16 vu16;
#define REG_IME (*(vu16 *)0x04000208)
#define REG_DISPSTAT (*(vu16 *)0x04000004)
#define REG_DIVCNT (*(vu16 *)0x04000280)

extern IrqState irqState;

extern GlobalBuffer globalBuffer;

extern const u16 tokiWaveUnlockIds[];
extern const u16 tokiWaveLockIds[];
extern const EntityFunc entityActionTable[];
extern u8 data_0213cfa0[];
extern u8 data_02fe0000[];

extern void OS_SetIrqFunction(u32 mask, void (*func)(void));

// Track id from the game state
void LoadTokiWave(void) {
    func_0208cb74(tokiWaveLockIds[gameState.unk_48]);
    m4aLockWaveData(tokiWaveLockIds[gameState.unk_48]);
}

void UnlockTokiWave(void) {
    m4aUnlockWaveData(tokiWaveUnlockIds[gameState.unk_48]);
}

void Irq_InitVBlank(void) {
    OS_SetIrqFunction(0x80, Irq_Bit7Handler);
    OS_SetIrqFunction(1, VBlankIntr);
    OS_SetIrqFunction(4, VCountIntr);
    OS_EnableIrqMask(5);
    (void)REG_IME;
    REG_IME = 1;
    REG_DISPSTAT |= 0x20;
    GX_VBlankIntr(1);
}

// VBlankIntr (0x02049a94): per-frame VBlank work. Uploads the pending screen buffer, runs the resource, display and
// character transfers, the subtask hook and the HBlank DMA restart, then raises the IRQ check flag in the shared block.
void VBlankIntr(void) {
    u8 context[0x1c];
    u32 index;
    u32 *shared;

    CP_SaveContext(context);
    MultiSioVSync();
    func_0208d5d4();
    if (frameState.transferLock == 0 && frameReady != 0) {
        index = drawBufferIndex ^ 1;
        if (data_021348f4[index] != 0) {
            data_021348f4[index] = 0;
            MIi_CpuCopyFast(data_0213cfa0 + (index << 13), (void *)(0x06000000 + ((data_02158fa0.disp->cnt & 0x1f00) << 3)), 0x2000);
        }
        ResourceCtrl();
        DispCtrlSet();
        func_02080ca4();
        CgTrans();
        CgSubTrans();
        frameReady = 0;
    }
    subtask_vblank();
    if (hblankDma.enabled != 0) {
        MI_StopDma(0);
        MI_HBlankDmaCopy16(0, hblankDma.src, hblankDma.dst, 2);
    }
    shared = (u32 *)0x02fe0000;
    shared += 0xc00;
    *(vu16 *)0x04000208;
    *(vu16 *)0x04000208 = 0;
    shared[0x3fe] |= 1;
    *(vu16 *)0x04000208;
    *(vu16 *)0x04000208 = 1;
    CPi_RestoreContext(context);
    while (*(vu16 *)0x04000280 & 0x8000) {
    }
}

// Hardware registers (volatile 16-bit I/O)
#define REG_IME (*(vu16 *)0x04000208)
#define REG_DISPSTAT (*(vu16 *)0x04000004)
#define REG_DIVCNT (*(vu16 *)0x04000280)

void VCountIntr(void) {
    OS_EnableIrqMask(5);
    irqState.handler = VCountIntr2;
}

void VCountIntr2(void) {
    OS_EnableIrqMask(5);
    GX_SetVCountEqVal(0);
    irqState.handler = VCountIntr;
}

void Irq_Bit7Handler(void) {
    MultiSioIntr();
}

void initializeVirtualScreenData(void) {
    globalBuffer.block = (u8 *)EL_GetGlobalAdr(0x20000, 0x20);
}

void finalizeVirtualScreenData(void) {
    if (globalBuffer.block == NULL) {
        return;
    }
    func_0208e188(globalBuffer.block);
    globalBuffer.block = NULL;
}

void refreshVirtualScreenData(u32 dstOffset, u32 srcOffset, u32 size) {
    MIi_CpuCopyFast(globalBuffer.block + srcOffset, (void *)(0x06004000 + dstOffset), size);
}

void Entity_RunAction(Entity *e) {
    if (objActionsFrozen == 0) {
        entityActionTable[e->action](e);
    }
    func_020857c8(e);
}

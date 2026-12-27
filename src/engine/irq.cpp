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

// Interrupts and related (module irq): wave data of the floor, VBlank and VCount handlers, the virtual screen buffer
// and Entity_RunAction.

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

extern void OS_SetIrqFunction(u32 mask, void (*func)(void));

// Track id from the game state
void LoadTokiWave(void) {
    m4aLoadWaveData(tokiWaveLockIds[gameState.floorNo]);
    m4aLockWaveData(tokiWaveLockIds[gameState.floorNo]);
}

// Unlocks the wave data of the current floor.
void UnlockTokiWave(void) {
    m4aUnlockWaveData(tokiWaveUnlockIds[gameState.floorNo]);
}

// Installs the VBlank, VCount and bit 7 interrupt handlers and turns interrupts on.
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
    m4aSoundVSync();
    if (frameState.transferLock == 0 && frameReady != 0) {
        index = drawBufferIndex ^ 1;
        if (bgScreenPageDirty[index] != 0) {
            bgScreenPageDirty[index] = 0;
            MIi_CpuCopyFast(bgScreenPages + (index << 13), (void *)(0x06000000 + ((bgBuffLayer1.disp->cnt & 0x1f00) << 3)), 0x2000);
        }
        ResourceCtrl();
        DispCtrlSet();
        RunCommandQueue();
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

// Re-enables the interrupts and makes VCountIntr2 the next handler (irqState.handler).
void VCountIntr(void) {
    OS_EnableIrqMask(5);
    irqState.handler = VCountIntr2;
}

// Re-enables the interrupts, sets the VCount line to 0 and switches back to VCountIntr.
void VCountIntr2(void) {
    OS_EnableIrqMask(5);
    GX_SetVCountEqVal(0);
    irqState.handler = VCountIntr;
}

// Runs MultiSioIntr.
void Irq_Bit7Handler(void) {
    MultiSioIntr();
}

// Allocates the 0x20000 byte buffer globalBuffer.block.
void initializeVirtualScreenData(void) {
    globalBuffer.block = (u8 *)EL_GetGlobalAdr(0x20000, 0x20);
}

// Frees the virtual screen buffer.
void finalizeVirtualScreenData(void) {
    if (globalBuffer.block == NULL) {
        return;
    }
    GlobalFree(globalBuffer.block);
    globalBuffer.block = NULL;
}

// Copies size bytes at srcOffset of the buffer to dstOffset of VRAM at 0x06004000.
void refreshVirtualScreenData(u32 dstOffset, u32 srcOffset, u32 size) {
    MIi_CpuCopyFast(globalBuffer.block + srcOffset, (void *)(0x06004000 + dstOffset), size);
}

// Runs the handler of the current action unless object actions are frozen, then draws the entity.
void Entity_RunAction(Entity *e) {
    if (objActionsFrozen == 0) {
        entityActionTable[e->action](e);
    }
    DrawEntity(e);
}

#include "sdk/gx/gx.h"
#include "sdk/gx/gx_vramcnt.h"
#include "sdk/os/os_lock.h"
#include "sdk/os/os_terminate.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/pm/pm.h"
#include "sdk/os/os_interrupts.h"

// Display control of the GX library: set-up, DISPSTAT interrupts, display on and off, graphics mode and master brightness.

s32 GXi_DmaId = 3;           // DMA channel of the GX loads (GX_SetDefaultDMA), -1: CPU copy
static u16 sIsDispOn = TRUE; // cleared by GX_DispOff
static u16 sDispMode;        // display mode of DISPCNT that GX_DispOff saves
u16 GXi_VRamLockId;          // lock ID of the VRAM banks

// Initializes the graphics hardware: power control, VRAM bank state, a lock ID, cleared 2D registers and identity
// affine parameters.
void GX_Init(void) {
    s32 lockId;

    *(volatile u16 *)0x04000304 |= 0x8000;
    *(volatile u16 *)0x04000304 = (*(volatile u16 *)0x04000304 & ~0x20e) | 0xe | 0x200;
    *(volatile u16 *)0x04000304 |= 1;
    GX_InitGXState();
    if (GXi_VRamLockId == 0) {
        do {
            lockId = OS_GetLockID();
            if (lockId == -3) {
                OS_Terminate();
            }
            GXi_VRamLockId = lockId;
        } while (GXi_VRamLockId == 0);
    }
    *(volatile u16 *)0x04000004 = 0;
    *(volatile u32 *)0x04000000 = 0;
    if (GXi_DmaId != -1) {
        if ((u32)GXi_DmaId > 3) {
            MI_NDmaFill(GXi_DmaId - 4, (void *)0x04000008, 0, 0x60);
            *(volatile u16 *)0x0400006c = 0;
            MI_NDmaFill(GXi_DmaId - 4, (void *)0x04001000, 0, 0x70);
        } else {
            MIi_DmaFill32(GXi_DmaId, (void *)0x04000008, 0, 0x60, 1);
            *(volatile u16 *)0x0400006c = 0;
            MIi_DmaFill32(GXi_DmaId, (void *)0x04001000, 0, 0x70, 1);
        }
    } else {
        MIi_CpuClear32(0, (void *)0x04000008, 0x60);
        *(volatile u16 *)0x0400006c = 0;
        MIi_CpuClear32(0, (void *)0x04001000, 0x70);
    }
    *(volatile u16 *)0x04000020 = 0x100;
    *(volatile u16 *)0x04000026 = 0x100;
    *(volatile u16 *)0x04000030 = 0x100;
    *(volatile u16 *)0x04000036 = 0x100;
    *(volatile u16 *)0x04001020 = 0x100;
    *(volatile u16 *)0x04001026 = 0x100;
    *(volatile u16 *)0x04001030 = 0x100;
    *(volatile u16 *)0x04001036 = 0x100;
}

// DISPSTAT (0x04000004) helpers; the interrupt toggles return the previous enable bit.

// Sets the display line of the V-count match in DISPSTAT.
void GX_SetVCountEqVal(u32 line) {
    volatile u16 *reg = (volatile u16 *)0x4000004;
    *reg = (u16)((*reg & 0x3f) | (((u32)line << 24) >> 16) | ((s32)(line & 0x100) >> 1));
}

// Enables or disables the H-blank interrupt request in DISPSTAT; returns the previous enable bit.
BOOL GX_HBlankIntr(BOOL enable) {
    volatile u16 *reg = (volatile u16 *)0x4000004;
    BOOL previous = *reg & 0x10;
    if (enable) {
        *reg |= 0x10;
    } else {
        *reg &= ~0x10;
    }
    return previous;
}

// Enables or disables the V-blank interrupt request in DISPSTAT; returns the previous enable bit.
BOOL GX_VBlankIntr(BOOL enable) {
    volatile u16 *reg = (volatile u16 *)0x4000004;
    BOOL previous = *reg & 0x8;
    if (enable) {
        *reg |= 0x8;
    } else {
        *reg &= ~0x8;
    }
    return previous;
}

// Returns the display-on flag that GX_DispOn and GX_DispOff keep.
u16 GX_IsDispOn(void) {
    return sIsDispOn;
}

// Turns the main display off, saving its display mode, and tells the PM library.
void GX_DispOff(void) {
    volatile u32 *dispcnt = (volatile u32 *)0x4000000;
    u32 value = *dispcnt;

    sIsDispOn = 0;
    sDispMode = (value & 0x30000) >> 16;
    *dispcnt = value & ~0x30000;
    PMi_SetDispOffCount();
}

// Turns the main display on again in the saved display mode (mode 1 if none was saved).
void GX_DispOn(void) {
    sIsDispOn = 1;
    if (sDispMode != 0) {
        *(volatile u32 *)0x4000000 = (*(volatile u32 *)0x4000000 & ~0x30000) | (sDispMode << 16);
    } else {
        *(volatile u32 *)0x4000000 = *(volatile u32 *)0x4000000 | 0x10000;
    }
}

// Sets the main engine display mode, BG mode and BG0 2D/3D select; the display mode is forced to 0 while the display is off.
void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0As3d) {
    u32 mode;
    volatile u32 *dispcnt = (volatile u32 *)0x4000000;

    mode = *dispcnt;
    sDispMode = dispMode;
    if (sIsDispOn == 0) {
        dispMode = 0;
    }
    *dispcnt = ((mode & 0xfff0fff0) | (dispMode << 16) | bgMode) | (bg0As3d << 3);
    if (sDispMode == 0) {
        sIsDispOn = 0;
    }
}

// Sets the BG mode of the sub engine.
void GXS_SetGraphicsMode(u32 mode) {
    volatile u32 *reg = (volatile u32 *)0x4001000;
    *reg = (*reg & ~7) | mode;
}

// Writes a master brightness register: 0 turns the effect off, positive brightens, negative darkens.
void GXx_SetMasterBrightness_(void *reg, u32 value) {
    u16 *half = (u16 *)reg;
    s32 brightness = (s32)value;
    if (brightness == 0) {
        *half = 0;
    } else if (brightness > 0) {
        *half = brightness | 0x4000;
    } else {
        *half = (-brightness) | 0x8000;
    }
}

// Returns the level of a master brightness register as a signed value: 0 when off, positive for brightening (0x4000),
// negative for darkening (0x8000). The magnitude is read through a volatile pointer because the ROM reads it again.
s32 GXx_GetMasterBrightness_(u16 *field) {
    u16 form;

    form = (u16)(*field & 0xc000);
    if (form == 0) {
        return 0;
    }
    if (form == 0x4000) {
        return *(volatile u16 *)field & 0x1f;
    }
    if (form == 0x8000) {
        return -(*(volatile u16 *)field & 0x1f);
    }
    return 0;
}

// Selects the DMA channel GX uses for its VRAM loads (-1 = CPU copy) and returns the previous channel (-1 when it was
// not one of the four hardware channels).
s32 GX_SetDefaultDMA(s32 dmaNo) {
    s32 oldDma = GXi_DmaId;
    u32 irq;

    if (oldDma != -1) {
        if ((u32)oldDma > 3) {
            MI_WaitNDma(oldDma - 4);
        } else {
            MI_WaitDma(oldDma);
        }
    }
    irq = OS_DisableInterrupts();
    GXi_DmaId = dmaNo;
    OS_RestoreInterrupts(irq);
    if ((u32)oldDma > 3) {
        oldDma = -1;
    }
    return oldDma;
}

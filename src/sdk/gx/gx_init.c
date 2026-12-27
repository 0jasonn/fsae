#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/gx_vramcnt.h"
#include "sdk/os/os_lock.h"
#include "sdk/os/os_terminate.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"

// Initializes the graphics hardware: power control, VRAM bank state, a lock ID, cleared 2D registers and identity
// affine parameters.
void GX_Init(void) {
    s32 lockId;

    *(volatile u16 *)0x04000304 |= 0x8000;
    *(volatile u16 *)0x04000304 = (*(volatile u16 *)0x04000304 & ~0x20e) | 0xe | 0x200;
    *(volatile u16 *)0x04000304 |= 1;
    GX_InitGXState();
    if ((&GXi_SavedDispMode)[1] == 0) {
        do {
            lockId = OS_GetLockID();
            if (lockId == -3) {
                OS_Terminate();
            }
            (&GXi_SavedDispMode)[1] = lockId;
        } while ((&GXi_SavedDispMode)[1] == 0);
    }
    *(volatile u16 *)0x04000004 = 0;
    *(volatile u32 *)0x04000000 = 0;
    if (GXi_DisplayState.defaultDma != -1) {
        if ((u32)GXi_DisplayState.defaultDma > 3) {
            MI_NDmaFill(GXi_DisplayState.defaultDma - 4, (void *)0x04000008, 0, 0x60);
            *(volatile u16 *)0x0400006c = 0;
            MI_NDmaFill(GXi_DisplayState.defaultDma - 4, (void *)0x04001000, 0, 0x70);
        } else {
            MIi_DmaFill32(GXi_DisplayState.defaultDma, (void *)0x04000008, 0, 0x60, 1);
            *(volatile u16 *)0x0400006c = 0;
            MIi_DmaFill32(GXi_DisplayState.defaultDma, (void *)0x04001000, 0, 0x70, 1);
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

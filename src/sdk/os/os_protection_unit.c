#include "sdk/os/os_protection.h"
#include "sdk/os/mpu_api.h"

// CP15 control helpers (DTCM, protection unit) and the region parameter dispatcher.
asm void OS_EnableDTCM(void) {
    mrc p15, 0, r0, c1, c0, 0
    orr r0, r0, #0x10000
    mcr p15, 0, r0, c1, c0, 0
    bx lr
}

// Returns the base address of the data TCM.
asm u32 OS_GetDTCMAddress(void) {
    mrc p15, 0, r0, c9, c1, 0
    ldr r1, =0xfffff000
    and r0, r0, r1
    bx lr
}

// Turns the protection unit on.
asm void OS_EnableProtectionUnit(void) {
    mrc p15, 0, r0, c1, c0, 0
    orr r0, r0, #0x1
    mcr p15, 0, r0, c1, c0, 0
    bx lr
}

// Turns the protection unit off.
asm void OS_DisableProtectionUnit(void) {
    mrc p15, 0, r0, c1, c0, 0
    bic r0, r0, #0x1
    mcr p15, 0, r0, c1, c0, 0
    bx lr
}

void (*OSi_ProtectionRegionSetterTable[8])(u32 value) = {
    Mpu_SetRegion0, Mpu_SetRegion1, Mpu_SetRegion2, Mpu_SetRegion3,
    Mpu_SetRegion4, Mpu_SetRegion5, Mpu_SetRegion6, Mpu_SetRegion7,
};
u32 (*OSi_ProtectionRegionGetterTable[8])(void) = {
    Mpu_GetRegion0, Mpu_GetRegion1, Mpu_GetRegion2, Mpu_GetRegion3,
    Mpu_GetRegion4, Mpu_GetRegion5, Mpu_GetRegion6, Mpu_GetRegion7,
};

// Writes value to the register of protection region number region.
void OS_SetProtectionRegionParam(u32 region, u32 value) {
    OSi_ProtectionRegionSetterTable[region](value);
}

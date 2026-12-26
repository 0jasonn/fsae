#include "sdk/pm/pm.h"
#include "global.h"
#include "types.h"
#include "sdk/os/os_interrupts.h"

// Applies PM sound, LED and amplifier state (0x0201d314).
s32 PMi_SetLCDPower(s32 mode, u32 value, s32 force, s32 useSound) {
    u32 cycles = 0x51d23;
    u32 zero = 0;

    if (mode != 0) {
        if (mode != 1) {
            goto return_true;
        }
        if (force == 0 && *(u32 *)0x02fffc3c - PMi_Work.lcdOffCount <= 7) {
            return 0;
        }

        if (value != 0) {
            if (useSound != 0) {
                if (PMi_SetLED(value) != 0) {
                    do {
                        OS_SpinWaitSysCycles(cycles);
                    } while (PMi_SetLED(value) != 0);
                }
            } else if (PMi_SetLEDAsync(value, 0, 0) != 0) {
                do {
                    OS_SpinWaitSysCycles(cycles);
                } while (PMi_SetLEDAsync(value, (PMiCallback)zero, zero) != 0);
            }
        }

        *(volatile u16 *)0x04000304 = *(volatile u16 *)0x04000304 | 1;
        if (PMi_SetAmp(PMi_Work.ampSwitch) != 0) {
            do {
                OS_SpinWaitSysCycles(cycles);
            } while (PMi_SetAmp(PMi_Work.ampSwitch) != 0);
        }
        goto return_true;
    }

    if (PMi_SetAmp(0) != 0) {
        do {
            OS_SpinWaitSysCycles(cycles);
        } while (PMi_SetAmp(0) != 0);
    }

    if (*(u32 *)0x02fffc3c - PMi_Work.dispOffCount <= 2) {
        PMi_WaitVBlank();
        PMi_WaitVBlank();
    }
    *(volatile u16 *)0x04000304 = *(volatile u16 *)0x04000304 & 0xfffe;
    PMi_Work.lcdOffCount = *(u32 *)0x02fffc3c;

    if (value != 0) {
        if (useSound != 0) {
            if (PMi_SetLED(value) != 0) {
                do {
                    OS_SpinWaitSysCycles(cycles);
                } while (PMi_SetLED(value) != 0);
            }
        } else if (PMi_SetLEDAsync(value, 0, 0) != 0) {
            do {
                OS_SpinWaitSysCycles(cycles);
            } while (PMi_SetLEDAsync(value, (PMiCallback)zero, zero) != 0);
        }
    }

return_true:
    return 1;
}

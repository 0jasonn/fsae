#include "global.h"
#include "types.h"
#include "sdk/gx/g2.h"

// Writes BLDCNT (brightness up 0x80 / down 0xc0 for the given planes) and BLDY (the absolute brightness) at reg + 4.
void G2x_SetBlendBrightness_(u32 reg, s32 plane, s32 brightness) {
    if (brightness < 0) {
        *(u16 *)reg = (u16)(plane | 0xc0);
        brightness = -brightness;
        *(u16 *)(reg + 4) = brightness;
    } else {
        *(u16 *)reg = (u16)(plane | 0x80);
        *(u16 *)(reg + 4) = brightness;
    }
}

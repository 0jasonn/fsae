#include "engine/functions.h"
#include "ui/widget/menu_scroll.h"

// ManualTocPanel_applyBgOffsets (0x020baef4): sets the layer bits of DISPCNT from the object flag, then the scroll
// registers of BG0, BG1 and BG2 (9-bit x/y for BG0 and BG1, x 8-bit for BG2) from the object's scroll values.
void ManualTocPanel_applyBgOffsets(ManualTocPanel *self) {
    u32 layers = (*(u32 *)0x04000000 & 0x1f00) >> 8;
    u32 bits;
    if (self->bits.hidden == 0) {
        bits = layers | 7;
    } else {
        bits = layers & ~7;
    }
    *(volatile u32 *)0x04000000 = (*(volatile u32 *)0x04000000 & ~0x1f00) | (bits << 8);
    *(u32 *)0x04000010 = ((0x200 - self->bgOffset[0].x) & 0x1ff) | ((((u32)(0x200 - self->bgOffset[0].y) << 23) >> 7) & 0x1ff0000);
    *(u32 *)0x04000014 = ((0x200 - self->bgOffset[1].x) & 0x1ff) | ((((u32)(0x200 - self->bgOffset[1].y) << 23) >> 7) & 0x1ff0000);
    *(u32 *)0x04000018 = ((0x100 - self->bgOffset[2].x) & 0xff) | ((((u32)(0x200 - self->bgOffset[2].y) << 23) >> 7) & 0x1ff0000);
}

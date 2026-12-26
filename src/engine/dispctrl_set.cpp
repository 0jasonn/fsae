#include "engine/functions.h"
#include "global.h"
#include "engine/display_state.h"
#include "sdk/gx/gx.h"
#include "sdk/os/dc_cache.h"
#include "knife/app/knife_manual.h"


// DispCtrlSet (0x02082aa8): flushes the display shadow block (displayStateLatched) and copies it to the main display
// registers (DISPCNT, the four backgrounds, the matrices and origins, the windows, the blend registers) and the master
// brightness.
void DispCtrlSet(void) {
    volatile u32 *dispcnt;
    volatile u16 *reg;
    DisplayState *block = &displayStateLatched;

    DC_FlushRange(block, 0x6c);
    dispcnt = (volatile u32 *)0x04000000;
    *dispcnt = ConvertDispCntToTWL(block->displayFlags, *dispcnt);
    reg = (volatile u16 *)0x04000000;
    reg[0x8 / 2] = block->bg[0].cnt;
    reg[0xa / 2] = block->bg[1].cnt;
    reg[0xc / 2] = block->bg[2].cnt;
    reg[0xe / 2] = block->bg[3].cnt;
    *(volatile u32 *)0x04000010 = (block->bg[0].scrollX & 0x1ff) | ((block->bg[0].scrollY << 16) & 0x1ff0000);
    *(volatile u32 *)0x04000014 = (block->bg[1].scrollX & 0x1ff) | ((block->bg[1].scrollY << 16) & 0x1ff0000);
    *(volatile u32 *)0x04000018 = (block->bg[2].scrollX & 0x1ff) | ((block->bg[2].scrollY << 16) & 0x1ff0000);
    *(volatile u32 *)0x0400001c = (block->bg[3].scrollX & 0x1ff) | ((block->bg[3].scrollY << 16) & 0x1ff0000);
    reg[0x20 / 2] = block->bg2Matrix[0];
    reg[0x22 / 2] = block->bg2Matrix[1];
    reg[0x24 / 2] = block->bg2Matrix[2];
    reg[0x26 / 2] = block->bg2Matrix[3];
    *(volatile u32 *)0x04000028 = (block->bg2Origin[1] << 16) | block->bg2Origin[0];
    *(volatile u32 *)0x0400002c = (block->bg2Origin[3] << 16) | block->bg2Origin[2];
    reg[0x30 / 2] = block->bg3Matrix[0];
    reg[0x32 / 2] = block->bg3Matrix[1];
    reg[0x34 / 2] = block->bg3Matrix[2];
    reg[0x36 / 2] = block->bg3Matrix[3];
    *(volatile u32 *)0x04000038 = (block->bg3Origin[1] << 16) | block->bg3Origin[0];
    *(volatile u32 *)0x0400003c = (block->bg3Origin[3] << 16) | block->bg3Origin[2];
    reg[0x40 / 2] = block->win0H;
    reg[0x42 / 2] = block->win1H;
    reg[0x44 / 2] = block->win0V;
    reg[0x46 / 2] = block->win1V;
    reg[0x48 / 2] = block->winIn;
    reg[0x4a / 2] = block->winOut;
    reg[0x4c / 2] = block->mosaic;
    reg[0x50 / 2] = block->blendCnt;
    reg[0x52 / 2] = block->blendAlpha;
    reg[0x54 / 2] = block->blendY;
    GXx_SetMasterBrightness_((void *)0x0400006c, mainMasterBrightness);
}

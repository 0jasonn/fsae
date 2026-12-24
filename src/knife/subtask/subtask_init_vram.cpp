#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_work.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "knife/subtask/subtask.h"
#include "sdk/gx/vram_group.h"
#include "engine/screen_globals.h"

// subTask_init_vram(int) (0x0209bf00): resets the frame and blink counters, the graphics mode and the four background
// control registers, then the scroll limits in the screen flags block
void subTask_init_vram(int mode) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&data_0217d348;

    (*work)->frameCount = 0;
    (*work)->blinkCount = 0;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
    subTaskSetBG3Offset_reset();
    GXS_SetGraphicsMode(0);
    Vram_SetBankGroupA(4);
    Vram_SetBankGroupB(0x80);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1090;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & 0x43) | 0x5100;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 0x5300;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x1500;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    if (mode == 0) {
        *(s32 *)((u8 *)&data_0217d23c + 0xfc) = 4;
        *(s32 *)((u8 *)&data_0217d23c + 0x100) = 0x3e;
        *(s32 *)((u8 *)&data_0217d23c + 0x104) = 0xa;
        *(s32 *)((u8 *)&data_0217d23c + 0x108) = 6;
        return;
    }
    *(s32 *)((u8 *)&data_0217d23c + 0xfc) = 0;
    *(s32 *)((u8 *)&data_0217d23c + 0x100) = 0;
    *(s32 *)((u8 *)&data_0217d23c + 0x104) = 0x1f;
    *(s32 *)((u8 *)&data_0217d23c + 0x108) = 0x1f;
}

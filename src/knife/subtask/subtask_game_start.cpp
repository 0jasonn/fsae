#include "engine/functions.h"
#include "knife/message/gamestart.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "sdk/gx/vram_group.h"
#include "knife/subtask/subtask_work.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/game_start.h"
#include "engine/screen_globals.h"

// Functions in this file (original names from the debug build):
//   subTask_game_start_reload (0x020c70ac). subTask_game_start_init_vram (0x020c70c8).


// subTask_game_start_reload (0x020c70ac): sets the state bytes of the subtask (1 and 2)
void subTask_game_start_reload(void) {
    ((u8 *)&data_0217d23c)[0xd0] = 1;
    ((u8 *)&data_0217d23c)[0xd1] = 2;
}

// subTask_game_start_init_vram (0x020c70c8): clears the work counters, resets the BG offsets, assigns the sub screen
// VRAM banks and sets up the four sub screen backgrounds. With a nonzero mode the window values are the game start ones.
void subTask_game_start_init_vram(s32 mode) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&data_0217d348;

    (*work)->frameCount = 0;
    (*work)->blinkCount = 0;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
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
        *(u32 *)(((u8 *)&data_0217d23c) + 0xfc) = 4;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x100) = 0x3e;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x104) = 0xa;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x108) = 6;
    } else {
        *(u32 *)(((u8 *)&data_0217d23c) + 0xfc) = 0;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x100) = 0;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x104) = 0x1f;
        *(u32 *)(((u8 *)&data_0217d23c) + 0x108) = 0x1f;
    }
}

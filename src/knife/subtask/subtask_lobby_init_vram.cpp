#include "engine/functions.h"
#include "knife/subtask/subtask_work.h"
#include "sdk/gx/vram_group.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "game/eff.h"
#include "ui/lobby.h"
#include "engine/screen_globals.h"

static inline u32 PackOfs(s32 x, s32 y) {
    return (u32)(((x << 0) & 0x01ff) | ((y << 16) & 0x01ff0000));
}

// Sets up the sub screen for the lobby: clears the work counters, scrolls BG1 and BG2, assigns VRAM banks and
// configures the four backgrounds.
void subTask_lobby_init_vram(void) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&subTaskWork;
    s32 zero = 0;
    s32 *px;
    s32 *py;

    (*work)->frameCount = zero;
    (*work)->blinkCount = zero;
    subTaskSetBG0Offset_reset();
    px = &screenResources.panelPos[1].x;
    py = &screenResources.panelPos[1].y;
    *py = zero;
    *px = zero - 0x100;
    *(volatile u32 *)0x04001014 = PackOfs(*px, *py);
    px = &screenResources.panelPos[2].x;
    py = &screenResources.panelPos[2].y;
    *px = zero - 0x100;
    *py = zero;
    *(volatile u32 *)0x04001018 = PackOfs(*px, *py);
    GXS_SetGraphicsMode(zero);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1090;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & 0x43) | 0x5100;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 0x5300;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x150c;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    screenFlags.blendPlane1 = 4;
    screenFlags.blendPlane2 = 0x3e;
    screenFlags.blendEv1 = 0xa;
    screenFlags.blendEv2 = 6;
}

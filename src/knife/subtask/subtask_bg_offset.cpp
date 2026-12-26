#include "knife/subtask/subtask_bg_offset.h"
#include "engine/screen_globals.h"

// Sets the scroll of a sub-screen background, as G2S_SetBGnOffset does
static inline void SubBg_setOffset(volatile u32 *reg, s32 x, s32 y) {
    *reg = (u32)((x & 0x1ff) | ((y << 16) & 0x01ff0000));
}

// subTaskSetBG0Offset_reset: scrolls sub BG0 back to the origin
void subTaskSetBG0Offset_reset(void) {
    s32 *x = &screenResources.panelPos[0].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[0].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001010, *x, *y);
}

// subTaskSetBG1Offset_reset: scrolls sub BG1 back to the origin
void subTaskSetBG1Offset_reset(void) {
    s32 *x = &screenResources.panelPos[1].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[1].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001014, *x, *y);
}

// subTaskSetBG2Offset_reset: scrolls sub BG2 back to the origin
void subTaskSetBG2Offset_reset(void) {
    s32 *x = &screenResources.panelPos[2].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[2].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001018, *x, *y);
}

// subTaskSetBG3Offset_reset: scrolls sub BG3 back to the origin
void subTaskSetBG3Offset_reset(void) {
    s32 *x = &screenResources.panelPos[3].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[3].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x0400101c, *x, *y);
}

#include "engine/functions.h"
#include "sdk/gx/gx_load.h"
#include "sdk/gx/gx.h"
#include "sdk/gx/g2.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"
#include "global.h"

// 0x0209aa2c subtask_dispReset, 0x0209aa58 subtask_vblank with its two function tables (.data 0x0211c148, 0x0211c158)

// subtask_dispReset (0x0209aa2c): toggles the OBJ layer bit of the sub screen display control register
void subtask_dispReset(bool on) {
    volatile u32 *dispcnt = (volatile u32 *)0x04001000;

    if (on) {
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1000;
    } else {
        *dispcnt = *dispcnt & ~0x1f00;
    }
}

typedef void (*SubtaskCopyFunc)(void *src, s32 offset, s32 size);

// Value of a background offset register: x in the low half, y in the high half, nine bits each
#define BG_OFFSET(x, y) (((u32)(x) & 0x1ff) | (((u32)(y) << 16) & 0x1ff0000))

// subtask_vblank (0x0209aa58): writes the display values of the subtask screen to the registers of the sub engine and
// does the transfers that were queued since the last vertical blank
void subtask_vblank(void) {
    GXx_SetMasterBrightness_((void *)0x0400106c, screenResources.brightness);
    G2x_SetBlendAlpha_((void *)0x04001050, screenResources.blendPlane1, screenResources.blendPlane2, screenResources.blendEv1,
                       screenResources.blendEv2);
    *(volatile u32 *)0x04001010 = BG_OFFSET(screenResources.panelPos[0].x, screenResources.panelPos[0].y);
    *(volatile u32 *)0x04001014 = BG_OFFSET(screenResources.panelPos[1].x, screenResources.panelPos[1].y);
    *(volatile u32 *)0x04001018 = BG_OFFSET(screenResources.panelPos[2].x, screenResources.panelPos[2].y);
    *(volatile u32 *)0x0400101c = BG_OFFSET(screenResources.panelPos[3].x, screenResources.panelPos[3].y);

    SubtaskCopyFunc screenFuncs[4] = {GXS_LoadBG0Scr, GXS_LoadBG1Scr, GXS_LoadBG2Scr, GXS_LoadBG3Scr};
    SubtaskCopyFunc charFuncs[4] = {GXS_LoadBG0Char, GXS_LoadBG1Char, GXS_LoadBG2Char, GXS_LoadBG3Char};

    for (u32 i = 0; i < screenResources.objPaletteCount; i++) {
        ScreenTransfer *entry = &screenResources.objPalette[i];
        GXS_LoadOBJPltt(entry->src, entry->offset, entry->size);
    }
    screenResources.objPaletteCount = 0;
    for (u32 i = 0; i < screenResources.bgPaletteCount; i++) {
        ScreenTransfer *entry = &screenResources.bgPalette[i];
        GXS_LoadBGPltt(entry->src, entry->offset, entry->size);
    }
    screenResources.bgPaletteCount = 0;
    for (u32 i = 0; i < 4; i++) {
        ScreenTransfer *screen = &screenResources.bgScreen[i];

        if (screen->size != 0) {
            screenFuncs[i](screen->src, screen->offset, screen->size);
            screen->size = 0;
        }
        for (u32 j = 0; j < screenResources.bgCharCount[i]; j++) {
            ScreenTransfer *entry = &screenResources.bgChar[i][j];
            charFuncs[i](entry->src, entry->offset, entry->size);
            entry->size = 0;
        }
        screenResources.bgCharCount[i] = 0;
    }
    for (u32 i = 0; i < screenResources.objCharCount; i++) {
        ScreenTransfer *entry = &screenResources.objChar[i];
        GXS_LoadOBJ(entry->src, entry->offset, entry->size);
    }
    screenResources.objCharCount = 0;
    subtaskVBlankCount++;
}

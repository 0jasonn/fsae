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
    GXx_SetMasterBrightness_((void *)0x0400106c, data_0217a23c.brightness);
    G2x_SetBlendAlpha_((void *)0x04001050, data_0217a23c.blendPlane1, data_0217a23c.blendPlane2, data_0217a23c.blendEv1,
                       data_0217a23c.blendEv2);
    *(volatile u32 *)0x04001010 = BG_OFFSET(data_0217a23c.panelPos[0].x, data_0217a23c.panelPos[0].y);
    *(volatile u32 *)0x04001014 = BG_OFFSET(data_0217a23c.panelPos[1].x, data_0217a23c.panelPos[1].y);
    *(volatile u32 *)0x04001018 = BG_OFFSET(data_0217a23c.panelPos[2].x, data_0217a23c.panelPos[2].y);
    *(volatile u32 *)0x0400101c = BG_OFFSET(data_0217a23c.panelPos[3].x, data_0217a23c.panelPos[3].y);

    SubtaskCopyFunc screenFuncs[4] = {BgScr_CopyBG0, BgScr_CopyBG1, BgScr_CopyBG2, BgScr_CopyBG3};
    SubtaskCopyFunc charFuncs[4] = {BgChar_CopyBG0, BgChar_CopyBG1, BgChar_CopyBG2, BgChar_CopyBG3};

    for (u32 i = 0; i < data_0217a23c.objPaletteCount; i++) {
        ScreenTransfer *entry = &data_0217a23c.objPalette[i];
        GXS_LoadOBJPltt(entry->src, entry->offset, entry->size);
    }
    data_0217a23c.objPaletteCount = 0;
    for (u32 i = 0; i < data_0217a23c.bgPaletteCount; i++) {
        ScreenTransfer *entry = &data_0217a23c.bgPalette[i];
        GXS_LoadBGPltt(entry->src, entry->offset, entry->size);
    }
    data_0217a23c.bgPaletteCount = 0;
    for (u32 i = 0; i < 4; i++) {
        ScreenTransfer *screen = &data_0217a23c.bgScreen[i];

        if (screen->size != 0) {
            screenFuncs[i](screen->src, screen->offset, screen->size);
            screen->size = 0;
        }
        for (u32 j = 0; j < data_0217a23c.bgCharCount[i]; j++) {
            ScreenTransfer *entry = &data_0217a23c.bgChar[i][j];
            charFuncs[i](entry->src, entry->offset, entry->size);
            entry->size = 0;
        }
        data_0217a23c.bgCharCount[i] = 0;
    }
    for (u32 i = 0; i < data_0217a23c.objCharCount; i++) {
        ScreenTransfer *entry = &data_0217a23c.objChar[i];
        GXS_LoadOBJ(entry->src, entry->offset, entry->size);
    }
    data_0217a23c.objCharCount = 0;
    data_0212c4c0++;
}

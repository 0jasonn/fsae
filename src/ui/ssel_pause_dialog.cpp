#include "engine/functions.h"
#include "game/scene.h"
#include "global.h"
#include "ui/stagesel.h"

// Stage select pause dialog. The source row pointer of the copy is a local initialised first and the VRAM destination a
// pointer local to 0x06000000, which keeps the register use.

// ssel_pause_dialogUpdate, 0x020784d8: copies the rows 4..0x15 (columns 1..0x1e) of the pause dialog buffer into the BG0 tile map.
int ssel_pause_dialogUpdate(void) {
    u16 *src = (u16 *)pauseDialogBuffer;
    u32 row;
    u32 col;
    u16 *dst = (u16 *)0x06000000;
    for (row = 4; row < 0x16; row++) {
        for (col = 1; col < 0x1f; col++) {
            dst[row * 0x20 + col] = src[row * 0x20 + col];
        }
    }
    return 0;
}

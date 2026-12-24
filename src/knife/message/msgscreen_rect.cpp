#include "knife/comm/msgscrn.h"

// getDialogXYZWH(...) (0x0204c3a4): measures the message of a message screen description and returns the position and
// size of its framed dialog in cells: x and y are placed according to the layout flags, width and height include the frame.
void getDialogXYZWH(s8 *x, s8 *y, s8 *width, s8 *height, u16 msgId, const void *src) {
    KnifeMsgScrn scrn;
    s32 rows;
    s32 size;
    s32 textCols;
    s32 cols;
    u8 lines;

    MIi_CpuCopy32(src, &scrn, sizeof(scrn));
    size = knife_GetFontStrWidth_04c2e0(msgId, 1, scrn.appWork);
    lines = size >> 16;
    textCols = scrn.textCols;
    rows = (size >> 24) * scrn.lineHeight + (lines << 1);
    if (textCols == 0) {
        textCols = (u16)size;
    }
    if (scrn.widthPx + 2 < textCols) {
        textCols = scrn.widthPx;
    }
    cols = (textCols + 7) / 8;
    if (scrn.layoutFlags & 8) {
        *y = 0;
    } else if (scrn.layoutFlags & 0x10) {
        *y = 12 - (rows + 2) / 2;
    } else if (scrn.layoutFlags & 0x20) {
        *y = 0x18 - (rows + 2);
    }
    *height = rows + 2;
    *x = 0;
    if (scrn.layoutFlags & 1) {
        cols = (cols + 1) & 0xfe;
        *x = 0x10 - (cols / 2 + 1);
        if (*x < 0) {
            *x = 0;
        }
    }
    *width = cols + 2;
}

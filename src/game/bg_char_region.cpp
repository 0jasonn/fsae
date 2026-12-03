#include "game/bg_text_cell.h"
#include "game/setbg.h"

void set_bg_char_xywh(u8 *buf, s32 x, s32 y, s32 w, s32 h, u16 palette, u16 character) {
    BgTextCell *cells;
    s32 row;
    s32 col;
    u16 base;

    for (row = 0; row < h; row++) {
        cells = (BgTextCell *)(buf + (x + (y + row) * 32) * 2);
        base = character + row * 32;
        for (col = 0; col < w; col++) {
            cells[col].character = base + col;
            cells[col].palette = palette;
        }
    }
}

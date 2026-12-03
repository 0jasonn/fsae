#include "game/setbg.h"
#include "game/bg_text_cell.h"

void set_bg_pal_xywh(u8 *buf, s32 x, s32 y, s32 w, s32 h, u16 palette) {
    BgTextCell *cells = (BgTextCell *)buf;
    for (s32 row = 0; row < h; ++row) {
        for (s32 col = 0; col < w; ++col) {
            cells[x + ((y + row) << 5) + col].palette = palette;
        }
    }
}

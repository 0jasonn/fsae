#include "game/bg_text_cell.h"
#include "game/setbg.h"


void set_bg_NULL_16_16_pal_chr(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize) {
    s32 top = x + (y << 5);
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *a = (BgTextCell *)(buf + (top << 1));
    BgTextCell *b = (BgTextCell *)(buf + (bottom << 1));
    *(u16 *)&a[0] = 0;
    *(u16 *)&b[0] = 0;
    *(u16 *)&a[1] = 0;
    *(u16 *)&b[1] = 0;
    a[0].character = charSize;
    a[0].palette = palette;
    b[0].character = charSize;
    b[0].palette = palette;
    a[1].character = charSize;
    a[1].palette = palette;
    b[1].character = charSize;
    b[1].palette = palette;
}

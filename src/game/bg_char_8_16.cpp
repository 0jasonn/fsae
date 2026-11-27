#include "game/setbg.h"
#include "game/bg_text_cell.h"

void set_bg_char_8_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize) {
    s32 top = x + (y << 5);
    BgTextCell *first = (BgTextCell *)(buf + (top << 1));
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *next = (BgTextCell *)(buf + (bottom << 1));
    first->character = charSize;
    first->palette = palette;
    charSize += 32;
    next->character = charSize;
    next->palette = palette;
}

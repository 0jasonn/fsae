#include "game/setbg.h"

void set_bg_NULL_16_16(u8 *buf, s32 x, s32 y) {
    s32 top = x + (y << 5);
    s32 bottom = x + ((y + 1) << 5);
    u16 *first = (u16 *)(buf + (top << 1));
    u16 *second = (u16 *)(buf + (bottom << 1));
    first[0] = 0;
    second[0] = 0;
    first[1] = 0;
    second[1] = 0;
}

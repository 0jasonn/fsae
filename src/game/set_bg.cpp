#include "game/bg_text_cell.h"
#include "game/setbg.h"
#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"

// Background map writers (module set_bg): character, palette and clear writes to cells of a 32-column map.

// Fills w by h cells at (x, y) with consecutive characters (the next row is 32 characters on) and the palette.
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

// set_bg_char_8_8(unsigned char*, long, long, unsigned short, unsigned short) (0x0209b394): sets the character and palette of one cell.
void set_bg_char_8_8(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize) {
    s32 offset = (x + (y << 5)) << 1;
    s32 mask = -0x400;

    *(u16 *)(buf + offset) = (*(u16 *)(buf + offset) & mask) | (charSize & ((u32)mask >> 22));
    *(u16 *)(buf + offset) = (*(u16 *)(buf + offset) & ~0xf000) | (((u32)palette << 28) >> 16);
}

// Writes a 2 by 2 cell picture: characters charSize, +1, +32 and +33 with the palette.
void set_bg_char_16_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize) {
    s32 top = x + (y << 5);
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *a = (BgTextCell *)(buf + (top << 1));
    BgTextCell *b = (BgTextCell *)(buf + (bottom << 1));
    a[0].character = charSize;
    a[0].palette = palette;
    b[0].character = (u16)(charSize + 32);
    b[0].palette = palette;
    a[1].character = (u16)(charSize + 1);
    a[1].palette = palette;
    b[1].character = (u16)(charSize + 33);
    b[1].palette = palette;
}

// set_bg_NULL_xywh(unsigned char*, long, long, long, long) (0x0209b4c0): clears a w by h rectangle of cells.
void set_bg_NULL_xywh(u8 *buf, s32 x, s32 y, s32 w, s32 h) {
    u8 *row;
    s32 i;

    row = buf + ((x + (y << 5)) << 1);
    for (i = 0; i < h; i++) {
        MI_CpuFill8(row, 0, w << 1);
        row += 0x40;
    }
}

// Sets the palette of w by h cells at (x, y).
void set_bg_pal_xywh(u8 *buf, s32 x, s32 y, s32 w, s32 h, u16 palette) {
    BgTextCell *cells = (BgTextCell *)buf;
    for (s32 row = 0; row < h; ++row) {
        for (s32 col = 0; col < w; ++col) {
            cells[x + ((y + row) << 5) + col].palette = palette;
        }
    }
}

// Clears 2 by 2 cells.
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

// Fills 2 by 2 cells with the same character and palette.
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

// Writes a picture one cell wide and two high: characters charSize and charSize + 32.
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

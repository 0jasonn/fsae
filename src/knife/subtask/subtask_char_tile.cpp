#include "engine/functions.h"
#include "game/setbg.h"
#include "game/bg_text_cell.h"
#include "engine/screen_globals.h"
#include "global.h"
#include "knife/subtask/subtask_work.h"
#include "knife/subtask/subtask_char_tile_api.h"

// Character code to tile number helpers for the subtask text, 0x0209aeb8 and 0x0209af98. Both map 'a' to 'f' (0x61..0x66)
// to c + 3 and ' ' to 0, '-' to 0x55. The digits map to c - 0x1a (subtask_char_tile_num) or c + 0x26 (the _alt variant).

// Maps a character code to its tile number for digits, space, '-' and 'a' to 'f'; other codes are returned as they are.
u32 subtask_char_tile_num(u32 c) {
    switch (c) {
    case 0x20:
        return 0;
    case 0x2d:
        return 0x55;
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
        return c - 0x1a;
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x65:
    case 0x66:
        return c + 3;
    default:
        return c;
    }
}

// Like subtask_char_tile_num, but the digits map to a second set of tiles.
u32 subtask_char_tile_num_alt(u32 c) {
    switch (c) {
    case 0x20:
        return 0;
    case 0x2d:
        return 0x55;
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
        return c + 0x26;
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x65:
    case 0x66:
        return c + 3;
    default:
        return c;
    }
}

// set_bg_num_8_16(unsigned char*, long, long, long, unsigned long, long, int) (0x0209b078): writes the number value as
// right aligned 8x16 text of size cells at (x, y) of the BG map buf, with the palette. The leading spaces of the hex
// text are skipped and the unused cells cleared. Returns the number of digits written.
s32 set_bg_num_8_16(u8 *buf, s32 x, s32 y, s32 palette, u32 value, s32 size, int flag) {
    s32 lead;
    s32 blank;
    BgTextCell *topCell;
    BgTextCell *upper;
    BgTextCell *bottomCell;
    BgTextCell *lower;
    s32 bottom;
    s32 digits;
    s32 top;
    s32 i;

    top = x + (y << 5);
    bottom = x + ((y + 1) << 5);
    upper = (BgTextCell *)(buf + (top << 1));
    lower = (BgTextCell *)(buf + (bottom << 1));
    digits = subtask_hex_ascii_work(flag, size, value);

    for (lead = 0; lead < digits; lead++) {
        // the hex text work pointer (subTaskWork) read through screenFlags
        if (screenFlags.work->hexText[lead] != 0x20) {
            break;
        }
    }
    digits -= lead;
    blank = size - digits;
    for (i = 0; i < blank; i++) {
        *(u16 *)&upper[i] = 0;
        *(u16 *)&lower[i] = 0;
    }
    topCell = upper + size - 1;
    bottomCell = lower + size - 1;
    i = 0;
    if (digits > 0) {
        while (i < digits) {
            topCell->palette = palette;
            bottomCell->palette = palette;
            topCell->character = subtask_char_tile_num(subTaskWork->hexText[size - (i + 1)]);
            bottomCell->character = topCell->character + 0x20;
            topCell--;
            bottomCell--;
            i++;
        }
    }
    return digits;
}

// set_bg_num_8_8(unsigned char*, long, long, long, unsigned long, long, int) (0x0209b1e0): writes the number value as
// right aligned 8x8 text of size cells at (x, y) of the BG map buf, with the palette. The leading spaces of the hex
// text are skipped and the unused cells cleared. Returns the number of digits written.
s32 set_bg_num_8_8(u8 *buf, s32 x, s32 y, s32 palette, u32 value, s32 size, int flag) {
    BgTextCell *topCell;
    BgTextCell *upper;
    s32 top;
    s32 blank;
    s32 digits;
    s32 i;
    s32 lead;

    top = x + (y << 5);
    upper = (BgTextCell *)(buf + (top << 1));
    digits = subtask_hex_ascii_work(flag, size, value);

    for (lead = 0; lead < digits; lead++) {
        // the hex text work pointer (subTaskWork) read through screenFlags
        if (screenFlags.work->hexText[lead] != 0x20) {
            break;
        }
    }
    digits -= lead;
    blank = size - digits;
    for (i = 0; i < blank; i++) {
        *(u16 *)&upper[i] = 0;
    }
    topCell = upper + size - 1;
    i = 0;
    if (digits > 0) {
        if (i < digits) {
            SubtaskStatusWork **work = &subTaskWork;

            do {
                topCell->palette = palette;
                topCell->character = subtask_char_tile_num_alt((*work)->hexText[size - (i + 1)]);
                topCell--;
                i++;
            } while (i < digits);
        }
    }
    return digits;
}

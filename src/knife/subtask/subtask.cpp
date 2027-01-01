#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_hblank.h"
#include "sdk/os/os_irq_state.h"
#include "knife/subtask/subtask_raster.h"
#include "sdk/gx/gx.h"
#include "engine/screen_globals.h"
#include "sdk/gx/gx_load.h"
#include "sdk/gx/g2.h"
#include "knife/subtask/subtask.h"
#include "engine/oam_ring.h"
#include "knife/subtask/subtask_work.h"
#include "engine/str_format.h"
#include "types.h"
#include "knife/subtask/subtask_hex_api.h"
#include "game/setbg.h"
#include "game/bg_text_cell.h"
#include "knife/subtask/subtask_char_tile_api.h"
#include "knife/subtask/subtask_data.h"
#include "game/eff.h"
#include "knife/subtask/subtask_init.h"
#include "ui/stagesel_common.h"
#include "sdk/os/os_protection.h"
#include "knife/app/knife_app.h"
#include "engine/radar_init.h"
#include "sdk/mi/mi_uncompress.h"
#include "engine/sound/m4a.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "sdk/gx/vram_group.h"
#include "knife/subtask/subtask_init_bg.h"
#include "engine/nns_g2d.h"
#include "engine/task_state.h"
#include "knife/subtask/subtask_title_api.h"
#include "ui/opening_api.h"
#include "game/keyread.h"
#include "knife/subtask/subtask_push_oam.h"
#include "knife/message/addoam.h"
#include "engine/res_player_api.h"
#include "engine/subtask_status.h"
#include "engine/res_chunk_b_api.h"
#include "game/bg_info.h"
#include "ui/lobby.h"
#include "ui/setuptext.h"

// The subtask screen, the sub screen of the game (0x0209a890-0x0209ddfc): blanking interrupts and the transfers of the
// vertical blank, text and number drawing, BG cells, the resource table, fades, the set up of the VRAM, BG and OBJ
// data, the title and "push start" parts, the drawing of the player status, the wall paper screen, the transfer queues
// to the sub screen, the scroll reset of the sub BGs and the clear screen buffer.

// HBlank handler of the subtask code: reads VCOUNT, then sets bit 1 of the IRQ check flag word (DTCM + 0x3ff8).
void subtask_hblank_irq(void) {
    u32 base = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3000;
    u16 vcount;

    vcount = *(volatile u16 *)0x04000006;
    *(volatile u32 *)(base + 0xff8) |= 2;
}

#define SUBTASK_REG_IME (*(volatile u16 *)0x04000208)

// subtask_make_lobby_raster (0x0209a8b8): fills the per-scanline offsets 0x1f to 0x9f with the negated offset of each
// of the four 32 line groups
void subtask_make_lobby_raster(void) {
    SubtaskRasterWork **work;
    s32 line0, line1, line2, line3;
    s32 *offset0 = &screenResources.slideX[0];
    work = (SubtaskRasterWork **)&subTaskWork;
    for (line0 = 0x1f; line0 < 0x3f; line0++) (*work)->rasterOffset[line0] = -*offset0;
    s32 *offset1 = &screenResources.slideX[1];
    for (line1 = 0x3f; line1 < 0x5f; line1++) (*work)->rasterOffset[line1] = -*offset1;
    s32 *offset2 = &screenResources.slideX[2];
    for (line2 = 0x5f; line2 < 0x7f; line2++) (*work)->rasterOffset[line2] = -*offset2;
    s32 *offset3 = &screenResources.slideX[3];
    for (line3 = 0x7f; line3 < 0x9f; line3++) (*work)->rasterOffset[line3] = -*offset3;
}

// subtask_init_hblank_raster (0x0209a974): mode 1 builds the lobby raster and enables the HBlank interrupt, mode 0
// fills every line with the first offset and disables it again
void subtask_init_hblank_raster(s32 mode) {
    s32 line;
    u16 savedIme;

    if (mode != 0) {
        subtask_make_lobby_raster();
        GX_HBlankIntr(1);
        savedIme = SUBTASK_REG_IME;
        SUBTASK_REG_IME = 0;
        OS_SetIrqFunction(2, subtask_hblank_irq);
        OS_EnableIrqMask(2);
        savedIme = SUBTASK_REG_IME;
        SUBTASK_REG_IME = 1;
    } else {
        s32 *group = &screenResources.slideX[0];
        SubtaskRasterWork **work = (SubtaskRasterWork **)&subTaskWork;
        for (line = 0; line < 0x100; line++) {
            (*work)->rasterOffset[line] = *group;
        }
        GX_HBlankIntr(0);
        savedIme = SUBTASK_REG_IME;
        SUBTASK_REG_IME = 0;
        OS_DisableIrqMask(2);
        savedIme = SUBTASK_REG_IME;
        SUBTASK_REG_IME = 1;
    }
}

// Sub screen display: the OBJ layer switch and the VBlank routine of the subtask with its two function tables.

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
    GXx_SetMasterBrightness_((void *)0x0400106c, screenResources.brightness);
    G2x_SetBlendAlpha_((void *)0x04001050, screenResources.blendPlane1, screenResources.blendPlane2, screenResources.blendEv1,
                       screenResources.blendEv2);
    *(volatile u32 *)0x04001010 = BG_OFFSET(screenResources.panelPos[0].x, screenResources.panelPos[0].y);
    *(volatile u32 *)0x04001014 = BG_OFFSET(screenResources.panelPos[1].x, screenResources.panelPos[1].y);
    *(volatile u32 *)0x04001018 = BG_OFFSET(screenResources.panelPos[2].x, screenResources.panelPos[2].y);
    *(volatile u32 *)0x0400101c = BG_OFFSET(screenResources.panelPos[3].x, screenResources.panelPos[3].y);

    SubtaskCopyFunc screenFuncs[4] = {GXS_LoadBG0Scr, GXS_LoadBG1Scr, GXS_LoadBG2Scr, GXS_LoadBG3Scr};
    SubtaskCopyFunc charFuncs[4] = {GXS_LoadBG0Char, GXS_LoadBG1Char, GXS_LoadBG2Char, GXS_LoadBG3Char};

    for (u32 i = 0; i < screenResources.objPaletteCount; i++) {
        ScreenTransfer *entry = &screenResources.objPalette[i];
        GXS_LoadOBJPltt(entry->src, entry->offset, entry->size);
    }
    screenResources.objPaletteCount = 0;
    for (u32 i = 0; i < screenResources.bgPaletteCount; i++) {
        ScreenTransfer *entry = &screenResources.bgPalette[i];
        GXS_LoadBGPltt(entry->src, entry->offset, entry->size);
    }
    screenResources.bgPaletteCount = 0;
    for (u32 i = 0; i < 4; i++) {
        ScreenTransfer *screen = &screenResources.bgScreen[i];

        if (screen->size != 0) {
            screenFuncs[i](screen->src, screen->offset, screen->size);
            screen->size = 0;
        }
        for (u32 j = 0; j < screenResources.bgCharCount[i]; j++) {
            ScreenTransfer *entry = &screenResources.bgChar[i][j];
            charFuncs[i](entry->src, entry->offset, entry->size);
            entry->size = 0;
        }
        screenResources.bgCharCount[i] = 0;
    }
    for (u32 i = 0; i < screenResources.objCharCount; i++) {
        ScreenTransfer *entry = &screenResources.objChar[i];
        GXS_LoadOBJ(entry->src, entry->offset, entry->size);
    }
    screenResources.objCharCount = 0;
    subtaskVBlankCount++;
}

// subtask_dma_oam() (0x0209ad08): updates the OAM manager and clears the number of OAM entries of the work block.
void subtask_dma_oam(void) {
    OamRing_Flush((OamRing *)&screenResources);
    OamRing_Clear((OamRing *)&screenResources);
    screenFlags.work->oamCount = 0;
}

extern "C" void *memchr(void *buf, u8 value, u32 size);

// Formats c into the 16 byte buffer d by mode a: decimal padded to width b with zeros (0) or spaces (1), plain decimal
// (2), hex padded to width b with zeros (4) or spaces (5), plain hex (6). Returns the length.
int hex_ascii_chg0(int a, int b, unsigned long c, void *d) {
    char fmtWide[5] = "%02d";
    char fmtNarrow[4] = "%2d";
    int len;

    MI_CpuFill8(d, 0, 0x10);
    switch (a) {
    case 0:
        fmtWide[2] = b + '0';
        Str_Sprintf((u8 *)d, (const u8 *)fmtWide, c);
        break;
    case 1:
        fmtNarrow[1] = b + '0';
        Str_Sprintf((u8 *)d, (const u8 *)fmtNarrow, c);
        break;
    case 2:
        Str_Sprintf((u8 *)d, (const u8 *)"%d", c);
        break;
    case 4:
        fmtWide[2] = b + '0';
        fmtWide[3] = 'x';
        Str_Sprintf((u8 *)d, (const u8 *)fmtWide, c);
        break;
    case 5:
        fmtNarrow[1] = b + '0';
        fmtNarrow[2] = 'x';
        Str_Sprintf((u8 *)d, (const u8 *)fmtNarrow, c);
        break;
    case 6:
        Str_Sprintf((u8 *)d, (const u8 *)"%x", c);
        break;
    }
    len = (u8 *)memchr(d, 0, 0x10) - (u8 *)d;
    return len;
}

// Calls hex_ascii_chg0 with the text buffer of the work block (offset 0x938). Returns the length of the text.
s32 subtask_hex_ascii_work(s32 a, s32 b, u32 c) {
    u8 *work = (u8 *)screenFlags.work;

    return hex_ascii_chg0(a, b, c, work + 0x938);
}

// Character code to tile number helpers for the subtask text, 0x0209aeb8 and 0x0209af98. Both map 'a' to 'f'
// (0x61..0x66) to c + 3 and ' ' to 0, '-' to 0x55. The digits map to c - 0x1a (subtask_char_tile_num) or c + 0x26 (the
// _alt variant).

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

// set_bg_char_8_8(unsigned char*, long, long, unsigned short, unsigned short) (0x0209b394): sets the character and
// palette of one cell.
void set_bg_char_8_8(u8 *buf, s32 x, s32 y, u16 palette, u16 charNo) {
    s32 offset = (x + (y << 5)) << 1;
    s32 mask = -0x400;

    *(u16 *)(buf + offset) = (*(u16 *)(buf + offset) & mask) | (charNo & ((u32)mask >> 22));
    *(u16 *)(buf + offset) = (*(u16 *)(buf + offset) & ~0xf000) | (((u32)palette << 28) >> 16);
}

// Writes a 2 by 2 cell picture: characters charNo, +1, +32 and +33 with the palette.
void set_bg_char_16_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charNo) {
    s32 top = x + (y << 5);
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *a = (BgTextCell *)(buf + (top << 1));
    BgTextCell *b = (BgTextCell *)(buf + (bottom << 1));
    a[0].character = charNo;
    a[0].palette = palette;
    b[0].character = (u16)(charNo + 32);
    b[0].palette = palette;
    a[1].character = (u16)(charNo + 1);
    a[1].palette = palette;
    b[1].character = (u16)(charNo + 33);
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
void set_bg_NULL_16_16_pal_chr(u8 *buf, s32 x, s32 y, u16 palette, u16 charNo) {
    s32 top = x + (y << 5);
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *a = (BgTextCell *)(buf + (top << 1));
    BgTextCell *b = (BgTextCell *)(buf + (bottom << 1));
    *(u16 *)&a[0] = 0;
    *(u16 *)&b[0] = 0;
    *(u16 *)&a[1] = 0;
    *(u16 *)&b[1] = 0;
    a[0].character = charNo;
    a[0].palette = palette;
    b[0].character = charNo;
    b[0].palette = palette;
    a[1].character = charNo;
    a[1].palette = palette;
    b[1].character = charNo;
    b[1].palette = palette;
}

// Writes a picture one cell wide and two high: characters charNo and charNo + 32.
void set_bg_char_8_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charNo) {
    s32 top = x + (y << 5);
    BgTextCell *first = (BgTextCell *)(buf + (top << 1));
    s32 bottom = x + ((y + 1) << 5);
    BgTextCell *next = (BgTextCell *)(buf + (bottom << 1));
    first->character = charNo;
    first->palette = palette;
    charNo += 32;
    next->character = charNo;
    next->palette = palette;
}

// _get_subtask_data(long) (0x0209b700): entry index of the table at subtaskDataTable
s32 _get_subtask_data(s32 index) {
    s32 *table = subtaskDataTable;

    return table[index];
}

// _get_subtask_data_size(long) (0x0209b714): size of entry index in the table at subtaskDataTable.
s32 _get_subtask_data_size(s32 index) {
    s32 *table = subtaskDataTable;

    return table[index + 1] - table[index];
}

// _get_subtask_data_lang(long) (0x0209b734): entry index of the table at subtaskLangData
s32 _get_subtask_data_lang(s32 index) {
    s32 *table = subtaskLangData;

    return table[index];
}

struct NNSG2dOamManagerInstance;

// _get_subtask_data_size_lang(long) (0x0209b748): size of entry index in the table at subtaskLangData.
s32 _get_subtask_data_size_lang(s32 index) {
    s32 *table = subtaskLangData;

    return table[index + 1] - table[index];
}

// Resets all OAM rings and reserves 0x7c OBJ slots of bank 1, from slot 4, for the manager.
void InitOamManager(NNSG2dOamManagerInstance *manager) {
    OamRing_ResetAll();
    OamRing_Alloc((OamRing *)manager, 4, 0x7c, 1);
}

// Screen effects (module eff): the table of running effects (effWorks) and the cut, fade and white effects.

// Returns the number of running screen effects.
s32 eff_get_state(void) {
    return screenResources.effCount;
}

// effwk_add() (0x0209b79c): appends a zeroed entry to the table and returns it.
EffWork *effwk_add(void) {
    EffWork *work = (EffWork *)effWorks + effCount;

    MI_CpuFill8(work, 0, 16);
    effCount++;
    return work;
}

// Removes the entry at index. (It is meant to move the later entries down, but copies from this entry to the next one,
// as the original does.)
void effwk_del(void *work, s32 index) {
    MI_CpuCopy8(work, (u8 *)work + 0x10, (effCount - (index + 1)) << 4);
    effCount--;
}

// eff_cut_out(void*, long) (0x0209b810): cut out effect, removes the entry.
int eff_cut_out(void *work, s32 index) {
    screenFlags.brightness = -16;
    effwk_del(work, index);
    return 1;
}

// eff_cut_in_init() (0x0209b830): adds a cut in entry.
void eff_cut_in_init(void) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 2;
    screenFlags.brightness = 0;
}

// eff_cut_in(void*, long) (0x0209b860): cut in effect, removes the entry.
int eff_cut_in(void *work, s32 index) {
    screenFlags.brightness = 0;
    effwk_del(work, index);
    return 1;
}

// eff_fade_out_init(long) (0x0209b880): adds a fade out entry that darkens by speed each frame.
void eff_fade_out_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 3;
    work->level = 0;
    work->speed = -speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the fade out; removes the entry once the level reaches -1.0.
int eff_fade_out(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    level += w->speed;
    w->level = level;
    if (level <= -0x10000) {
        *brightness = -16;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_fade_in_init(long) (0x0209b90c): adds a fade in entry starting at -0x10000.
void eff_fade_in_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 4;
    work->level = -0x10000;
    work->speed = speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the fade in; removes the entry once the level reaches 0.
int eff_fade_in(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// Like eff_fade_in, for entries of kind 5.
int eff_fade_in2(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness;
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_white_out_init(long) (0x0209b9cc): adds a white out entry from 0 upwards.
void eff_white_out_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 6;
    work->level = 0;
    work->speed = speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the white out; removes the entry once the level reaches 1.0.
int eff_white_out(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0x10000) {
        *brightness = 16;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_white_in_init(long) (0x0209ba50): adds a white in entry from 0x10000 downwards.
void eff_white_in_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 7;
    work->level = 0x10000;
    work->speed = -speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the white in; removes the entry once the level reaches 0.
int eff_white_in(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level <= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// subTaskEffect() (0x0209bad8): runs every effect in the table at effWorks (count in effCount). An effect
// that finishes (its step returns non-zero) has removed itself, so the index only advances while the result is 0.
void subTaskEffect(void) {
    s32 done = 0;
    s32 index = 0;

    if (effCount > 0) {
        EffWork *table = (EffWork *)effWorks;

        do {
            EffWork *work = &table[index];

            switch (work->kind) {
            case 0:
                effwk_del(work, index);
                done = 1;
                break;
            case 1:
                done = eff_cut_out(work, index);
                break;
            case 2:
                done = eff_cut_in(work, index);
                break;
            case 3:
                done = eff_fade_out(work, index);
                break;
            case 4:
                done = eff_fade_in(work, index);
                break;
            case 5:
                done = eff_fade_in2(work, index);
                break;
            case 6:
                done = eff_white_out(work, index);
                break;
            case 7:
                done = eff_white_in(work, index);
                break;
            }
            if (done == 0) {
                index++;
            }
        } while (index < effCount);
    }
}

// Loads and decompresses the subtask data file of language (./subtask_<region>_<lang>.cmp) into a new buffer
// (subtaskLangData), freeing the previous one.
void subTaskInit_lang(int language) {
    u32 size;
    void *file;
    void *block;

    if (subtaskLangData != 0) {
        GlobalFree(subtaskLangData);
        subtaskLangData = 0;
    }
    switch (language) {
    case 0:
        file = loadFile(&size, "./subtask_jp.cmp", -32);
        break;
    case 1:
        file = loadFile(&size, "./subtask_us_en.cmp", -32);
        break;
    case 2:
        file = loadFile(&size, "./subtask_eu_en.cmp", -32);
        break;
    case 3:
        file = loadFile(&size, "./subtask_eu_gr.cmp", -32);
        break;
    case 4:
        file = loadFile(&size, "./subtask_eu_fr.cmp", -32);
        break;
    case 5:
        file = loadFile(&size, "./subtask_us_fr.cmp", -32);
        break;
    case 6:
        file = loadFile(&size, "./subtask_eu_sp.cmp", -32);
        break;
    case 7:
        file = loadFile(&size, "./subtask_us_sp.cmp", -32);
        break;
    case 8:
        file = loadFile(&size, "./subtask_eu_it.cmp", -32);
        break;
    case 9:
        file = loadFile(&size, "./subtask_eu_du.cmp", -32);
        break;
    }
    block = EL_GetGlobalAdr(*(u32 *)file >> 8, 4);
    MI_UncompressLZ16(file, block);
    GlobalFree(file);
    subtaskLangData = (s32 *)block;
}

// subTaskInit (0x0209bcf4): clears the subtask buffers and the two backdrop colours, sets up the status work block in
// DTCM (subTaskWork) with its four player entries, loads the common subtask file and then the language data and the
// OAM manager
void subTaskInit(void) {
    SubtaskStatusWork **workPtr; // subTaskWork as the pointer to the status work
    s32 i;
    u32 size;
    void *file;
    void *block;

    *(u16 *)0x05000000 = 0x7fff;
    *(u16 *)0x05000400 = 0x7fff;
    MI_CpuFill8(&screenResources, 0, 0x3110);
    OS_EnableDTCM();
    MI_CpuFill8(subtaskStatusWorkBuffer, 0, 0x948);
    workPtr = (SubtaskStatusWork **)&subTaskWork;
    *workPtr = (SubtaskStatusWork *)subtaskStatusWorkBuffer;
    for (i = 0; i < 4; i++) {
        SUBTASK_PLAYER_WORK *status = &(*workPtr)->status[i];
        status->linkOk = 0;
        screenResources.linkShown[i] = status->linkOk;
        status->playerColor = i;
        status->daikaitengiri = 0;
        status->mastersword = 0;
        status->kazenosinden = 0;
        status->tokinoshinden = 0;
        status->shuurenjo = 0;
        status->moriKey = 0;
        status->iceKey = 0;
        status->fireKey = 0;
        status->medalValue = 0;
        status->ruppyValue = 0;
    }
    (*workPtr)->status[0].isLocal = 1;
    subtaskDataTable = 0;
    file = loadFile(&size, "./subtask.cmp", 0x20);
    block = EL_GetGlobalAdr(*(u32 *)file >> 8, 4);
    MI_UncompressLZ16(file, block);
    GlobalFree(file);
    subtaskDataTable = (s32 *)block;
    subtaskLangData = 0;
    subTaskInit_lang(KnifeApp_getCurrentLanguage(KnifeApp_getInstance()));
    InitOamManager((NNSG2dOamManagerInstance *)&screenResources);
    subTaskId = 0x7f;
    ChangeSubTask(0);
}

// Reserves the first free cell. A full pool leaves the output index untouched and returns the pool base.
NNSG2dCellAnimation *subTask_GetNewCellAnimation(s32 *outIndex) {
    NNSG2dCellAnimation *result = screenResources.cells;
    s32 index = 0;

    do {
        if (screenResources.cellDrawn[index] == 0) {
            result += index;
            *outIndex = index;
            screenResources.cellDrawn[index] = 1;
            break;
        }
        index++;
    } while (index < 0x80);
    return result;
}

// ClearCellDrawn (0x0209bee4): clears the 0x80 bytes of screenResources.cellDrawn
void ClearCellDrawn(void) {
    MI_CpuFill8(screenResources.cellDrawn, 0, 0x80);
}

// subTask_init_vram(int) (0x0209bf00): resets the frame and blink counters, the graphics mode and the four background
// control registers, then the scroll limits in the screen flags block
void subTask_init_vram(int mode) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&subTaskWork;

    (*work)->frameCount = 0;
    (*work)->blinkCount = 0;
    subTaskSetBG0Offset_reset();
    subTaskSetBG1Offset_reset();
    subTaskSetBG2Offset_reset();
    subTaskSetBG3Offset_reset();
    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1090;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & 0x43) | 0x5100;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 0x5300;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x1500;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    if (mode == 0) {
        *(s32 *)((u8 *)&screenFlags + 0xfc) = 4;
        *(s32 *)((u8 *)&screenFlags + 0x100) = 0x3e;
        *(s32 *)((u8 *)&screenFlags + 0x104) = 0xa;
        *(s32 *)((u8 *)&screenFlags + 0x108) = 6;
        return;
    }
    *(s32 *)((u8 *)&screenFlags + 0xfc) = 0;
    *(s32 *)((u8 *)&screenFlags + 0x100) = 0;
    *(s32 *)((u8 *)&screenFlags + 0x104) = 0x1f;
    *(s32 *)((u8 *)&screenFlags + 0x108) = 0x1f;
}

extern "C" void subTask_init_bg3(int charId, int palId, int scrId);
// Loads the character, palette and screen files (ids in subtaskDataTable, -1 for none) of BG3 and sends them to VRAM,
// the palette as an extended palette.
void subTask_init_bg3(int charId, int palId, int scrId) {
    BGInfo *bg;
    NNSG2dCharacterData *charData;
    NNSG2dPaletteData *palData;
    NNSG2dScreenData *scrData;
    s32 size;
    void *mem;

    if (charId > -1) {
        bg = &screenResources.bg[3].info;
        bg->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->charBuf, mem, size);
        bg->charBuf = mem;
        NNS_G2dGetUnpackedBGCharacterData(mem, &bg->charChunk);
        charData = bg->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = bg->charChunk;
        subTaskSendBgChar(3, charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        bg = &screenResources.bg[3].info;
        bg->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->palBuf, mem, size);
        bg->palBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        GXS_BeginLoadBGExtPltt();
        palData = bg->palChunk;
        GXS_LoadBGExtPltt(palData->pRawData, 0x6000, palData->szByte);
        GXS_EndLoadBGExtPltt();
    }
    if (scrId > -1) {
        bg = &screenResources.bg[3].info;
        bg->scrBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(scrId));
        size = _get_subtask_data_size(scrId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->scrBuf, mem, size);
        bg->scrBuf = mem;
        NNS_G2dGetUnpackedScreenData(mem, &bg->scrChunk);
        scrData = bg->scrChunk;
        DC_FlushRange(scrData->rawData, scrData->szByte);
        scrData = bg->scrChunk;
        subTaskSendScr(3, scrData->rawData, 0, scrData->szByte);
    }
}

extern "C" void subTask_init_bg2(int charId, int palId, int scrId);
// The same as subTask_init_bg3 for BG2, with a standard BG palette whose first colour is cleared.
void subTask_init_bg2(int charId, int palId, int scrId) {
    BGInfo *bg;
    NNSG2dCharacterData *charData;
    NNSG2dScreenData *scrData;
    s32 size;
    void *mem;

    if (charId > -1) {
        bg = &screenResources.bg[2].info;
        bg->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->charBuf, mem, size);
        bg->charBuf = mem;
        NNS_G2dGetUnpackedBGCharacterData(mem, &bg->charChunk);
        charData = bg->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = bg->charChunk;
        subTaskSendBgChar(2, charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        bg = &screenResources.bg[2].info;
        bg->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->palBuf, mem, size);
        bg->palBuf = mem;
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        *(u16 *)bg->palChunk->pRawData = 0;
        DC_FlushRange(bg->palChunk->pRawData, 0x200);
        subTaskSendBgPlt(bg->palChunk->pRawData, 0, 0x200);
    }
    if (scrId > -1) {
        bg = &screenResources.bg[2].info;
        bg->scrBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(scrId));
        size = _get_subtask_data_size(scrId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(bg->scrBuf, mem, size);
        bg->scrBuf = mem;
        NNS_G2dGetUnpackedScreenData(mem, &bg->scrChunk);
        scrData = bg->scrChunk;
        DC_FlushRange(scrData->rawData, scrData->szByte);
        scrData = bg->scrChunk;
        subTaskSendScr(2, scrData->rawData, 0, scrData->szByte);
    }
}

s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

extern "C" void subTask_init_bg2_lang(int a, int b);
// Loads the language-specific character data a (-1 for none) of BG2 and sends it to VRAM at offset b.
void subTask_init_bg2_lang(int a, int b) {
    ScreenBgSlot *bg;
    NNSG2dCharacterData *obj;
    s32 size;
    void *mem;

    if (a <= -1) {
        return;
    }
    bg = &screenResources.bg[2];
    bg->langCharBuf = (void *)((s32)subtaskLangData + _get_subtask_data_lang(a));
    size = _get_subtask_data_size_lang(a);
    mem = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(bg->langCharBuf, mem, size);
    bg->langCharBuf = mem;
    NNS_G2dGetUnpackedBGCharacterData(mem, &bg->langCharChunk);
    obj = bg->langCharChunk;
    DC_FlushRange(obj->pRawData, obj->szByte);
    obj = bg->langCharChunk;
    subTaskSendBgChar(2, obj->pRawData, b, obj->szByte);
}

// Sets the sub display control for the subtask layout, loads the cell, animation, character and palette files with an
// id above -1 into screenObjInfo, sends the last two to VRAM and resets the two proxies.
void subTask_init_obj(int charId, int palId, int cellId, int animId) {
    OBJInfo *info;
    NNSG2dCharacterData *charData;
    NNSG2dPaletteData *palData;
    s32 size;
    void *mem;
    u32 *dispcnt;

    dispcnt = (u32 *)0x04001000;
    *dispcnt = *dispcnt & 0xffcfffef;
    info = &screenObjInfo;
    if (cellId > -1) {
        info->cellBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(cellId));
        size = _get_subtask_data_size(cellId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->cellBuf, mem, size);
        info->cellBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedCellBank(info->cellBuf, &info->cellBank);
    }
    if (animId > -1) {
        info->animBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(animId));
        size = _get_subtask_data_size(animId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->animBuf, mem, size);
        info->animBuf = mem;
        DC_FlushRange(mem, size);
        NNS_G2dGetUnpackedAnimBank(info->animBuf, &info->animBank);
    }
    if (charId > -1) {
        info->charBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(charId));
        size = _get_subtask_data_size(charId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->charBuf, mem, size);
        info->charBuf = mem;
        NNS_G2dGetUnpackedCharacterData(mem, &info->charChunk);
        charData = info->charChunk;
        DC_FlushRange(charData->pRawData, charData->szByte);
        charData = info->charChunk;
        subTaskSendObjChar(charData->pRawData, 0, charData->szByte);
    }
    if (palId > -1) {
        info->palBuf = (void *)((u8 *)subtaskDataTable + _get_subtask_data(palId));
        size = _get_subtask_data_size(palId);
        mem = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(info->palBuf, mem, size);
        info->palBuf = mem;
        NNS_G2dGetUnpackedPaletteData(mem, &info->palChunk);
        palData = info->palChunk;
        DC_FlushRange(palData->pRawData, palData->szByte);
        palData = info->palChunk;
        subTaskSendObjPlt(palData->pRawData, 0, palData->szByte);
    }
    NNS_G2dInitImageProxy(&info->image);
    NNS_G2dInitImagePaletteProxy(&info->imagePalette);
}

s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

extern "C" void subTask_init_obj_lang(int a, int b);
// Loads the language-specific OBJ character data a (-1 for none) and sends it to VRAM at offset b.
void subTask_init_obj_lang(int a, int b) {
    OBJInfo *info;
    NNSG2dCharacterData *obj;
    s32 size;
    void *mem;

    if (a <= -1) {
        return;
    }
    info = (OBJInfo *)(u8 *)&screenObjInfo;
    info->langCharBuf = (void *)((s32)subtaskLangData + _get_subtask_data_lang(a));
    size = _get_subtask_data_size_lang(a);
    mem = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(info->langCharBuf, mem, size);
    info->langCharBuf = mem;
    NNS_G2dGetUnpackedCharacterData(mem, &info->langCharChunk);
    obj = info->langCharChunk;
    DC_FlushRange(obj->pRawData, obj->szByte);
    obj = info->langCharChunk;
    subTaskSendObjChar(obj->pRawData, b, obj->szByte);
}

// subtask title and push start functions, 0x0209c6c0 to 0x0209c88c.

// subTask_empty_0 (0x0209c6c0): empty function, a table entry
void subTask_empty_0(void) {
}

// subTask_empty_1 (0x0209c6c4): empty function, a table entry
void subTask_empty_1(void) {
}

// Sub task step that waits until no effect runs, then changes to the requested sub task.
void subTask_nop(void) {
    if (screenResources.effCount <= 0) {
        ChangeSubTask(requestedSubTaskId);
    }
}

// Sets up the sub screen of the title: video memory, BG 3 graphics, wireless icon, BG 3 and OBJ on, cut in.
void subTask_title_init(void) {
    KnifeApp *app;

    screenResources.titleTimer = 0;
    subTask_init_vram(0);
    subTask_init_bg3(12, 13, 14);
    subTask_setupBuffer(0);
    Knife_Message_setPendingPtr(0);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.y = 0;
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1800;
    eff_cut_in_init();
}

// Ends the title sub task: clears the drawn cells and starts a white out.
void subTask_title_end(void) {
    ClearCellDrawn();
    eff_white_out_init(0x1000);
}

// subTask_title() (0x0209c770): counts up to 0x5a, then moves to subtask 2
void subTask_title(void) {
    s32 timer = screenResources.titleTimer;

    if (timer <= 0x5a) {
        timer++;
        screenResources.titleTimer = timer;
        return;
    }
    ChangeSubTask(2);
}

// Loads the BG and OBJ graphics of the push start screen, with the language parts, and fades in with the layers off.
void subTask_push_start_init(void) {
    SubtaskPushStartWork *work;
    KnifeApp *app;

    work = (SubtaskPushStartWork *)screenFlags.work;
    work->phase = 0;
    subTask_init_vram(0);
    subTask_init_bg3(15, 16, 17);
    subTask_init_bg2(18, 19, 35);
    subTask_init_bg2_lang(0, 0x2000);
    subTask_init_obj(23, 26, -1, -1);
    subTask_init_obj_lang(1, 0x2000);
    subTask_setupBuffer(0);
    Knife_Message_setPendingPtr(0x100);
    app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.y = 0;
    *(volatile u32 *)0x04001000 = *(volatile u32 *)0x04001000 & ~0x1f00;
    eff_fade_in_init(0x888);
}

// Turns the sub screen layers off and frees the slots and OBJ data.
void subTask_push_start_end(void) {
    u32 i;

    *(volatile u32 *)0x04001000 = *(volatile u32 *)0x04001000 & ~0x1f00;
    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    subTask_free_objinfo(&screenObjInfo);
}

// subTask_push_start() (0x0209c88c): the "push start" screen. A blink counter toggles the screen mode every 45 frames,
// then after the first 30 frames the press sets the phase and the phase steps through the fade-out sequence.

// Display control word (REG_DISPCNT). Bits 8 to 12 are the layer enables toggled by the blink.
#define SUBTASK_DISPCNT (*(volatile u32 *)0x04001000)

// Sub task of the push start screen: blinks the prompt; A, START or the end of the demo makes it flash, then changes to
// sub task 3 and skips the demo.
void subTask_push_start(void) {
    SubtaskPushStartWork **work;

    if (taskId == 0 || taskId == 0xb) {
        SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        return;
    }
    work = (SubtaskPushStartWork **)&subTaskWork;
    if ((*work)->phase == 0) {
        if ((*work)->frameCount % 45 == 0) {
            (*work)->blinkCount++;
            if ((*work)->blinkCount & 1) {
                SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
            } else {
                SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
            }
        }
        if ((*work)->frameCount > 30) {
            if ((keysPressed & 9) != 0 || is_op_demo_end()) {
                (*work)->phase = 1;
                if (keysPressed & 9) {
                    SoundReq(0x3e);
                }
            }
        }
    } else {
        (*work)->phase++;
        if ((*work)->phase < 5) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else if ((*work)->phase < 10) {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        } else if ((*work)->phase < 15) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else if ((*work)->phase < 20) {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
        } else if ((*work)->phase < 40) {
            SUBTASK_DISPCNT = (SUBTASK_DISPCNT & ~0x1f00) | 0x400;
        } else {
            SUBTASK_DISPCNT = SUBTASK_DISPCNT & ~0x1f00;
            ChangeSubTask(3);
            op_demo_skip();
        }
    }
    (*work)->frameCount++;
}

// Subtask draw helpers: item icons and values written into BG cells, and the OAM helpers.

// subtask_draw_total_ruppy (0x0209ca38): number of ruppies, then the rupee icon to its right.
void subtask_draw_total_ruppy(s32 x, s32 y, u32 mode, u8 *buf) {
    s32 width = set_bg_num_8_16(buf, x, y, 4, mode, 8, 1);

    set_bg_NULL_16_16(buf, x - 2, y);
    set_bg_char_16_16(buf, x + 6 - width, y, 5, 0x7e);
}

// Writes the medal count as 3 cells of 8x8 digits at (x, y).
void subtask_draw_medal(s32 x, s32 y, u32 mode, u8 *buf) {
    set_bg_num_8_8(buf, x, y, 1, mode, 3, 0);
}

// Draws the 16x16 great spin attack (daikaitengiri) icon at (x, y), or a blank when mode is 0.
void subtask_draw_daikaitengiri(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 1, 0x6e);
    }
}

// Draws the 16x16 Master Sword icon at (x, y), or a blank when mode is 0.
void subtask_draw_mastersword(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 1, 0x70);
    }
}

// Draws the 16x16 wind temple (kazenosinden) icon at (x, y), or a blank when mode is 0.
void subtask_draw_kazenosinden(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 3, 0x72);
    }
}

// Draws the 16x16 temple of time (tokinoshinden) icon at (x, y), or a blank when mode is 0.
void subtask_draw_tokinoshinden(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 3, 0x74);
    }
}

// Draws the 16x16 training ground (shuurenjo) icon at (x, y), or a blank when mode is 0.
void subtask_draw_shuurenjo(s32 x, s32 y, u32 mode, u8 *buf) {
    if (mode == 0) {
        set_bg_NULL_16_16(buf, x, y);
    } else {
        set_bg_char_16_16(buf, x, y, 4, 0x76);
    }
}

// subtask_draw_mori_key (0x0209cc80): the key icon, palette depends on the mode (1 to 3).
void subtask_draw_mori_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7b);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7b);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 5, 0x7b);
        break;
    }
}

// Subtask draw helpers, 0x0209cd18 to 0x0209cdb0: queue a BG character write for mode 1 to 3.

// Draws the 8x16 ice key icon at (x, y) in the palette of mode 1 to 3; nothing for 0.
void subtask_draw_ice_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7c);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7c);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 7, 0x7c);
        break;
    }
}

// Draws the 8x16 fire key icon at (x, y) in the palette of mode 1 to 3; nothing for 0.
void subtask_draw_fire_key(s32 x, s32 y, u32 mode, u8 *buf) {
    switch (mode) {
    case 0:
        break;
    case 1:
        set_bg_char_8_16(buf, x, y, 4, 0x7d);
        break;
    case 2:
        set_bg_char_8_16(buf, x, y, 3, 0x7d);
        break;
    case 3:
        set_bg_char_8_16(buf, x, y, 6, 0x7d);
        break;
    }
}

extern u8 subtaskPlayerColors[];

// Write attr0 and attr1 together, followed by the tile, priority and palette in attr2.
BOOL subtask_draw_oam(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr) {
    attr->attr01 = (u32)shape | ((u32)y & 0xff) | (((u32)x << 23) >> 7);
    attr->attr2 = (u16)(charNo | 0x400 | ((u32)palette << 12));
    return TRUE;
}

// Like subtask_draw_oam, with an OAM effect added to the first two attributes; returns TRUE.
BOOL subtask_draw_oam_eff(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr, GXOamEffect effect) {
    attr->attr01 = (u32)shape | ((u32)y & 0xff) | (((u32)x << 23) >> 7) | (u32)effect;
    attr->attr2 = (u16)(charNo | 0x400 | ((u32)palette << 12));
    return TRUE;
}

// Adds the OBJ of the "you" marker at (x, y) with the palette.
BOOL subtask_draw_oam_you(s32 x, s32 y, s32 palette, GXOamAttr *attr) {
    return subtask_draw_oam(x, y, 0x140, palette, (GXOamShape)0x80004000, attr);
}

// Writes the OBJ of the Link cell animation at (x, y) with priority 1, ticks it by c and returns the number of OBJ.
s32 subtask_draw_oam_link(s32 x, s32 y, NNSG2dCellAnimation *anim, GXOamAttr *attr, s32 c) {
    s32 i;
    s32 pos[2];
    s32 count;

    pos[0] = x;
    pos[1] = y;
    count = NNS_G2dMakeCellToOams(attr, 4, anim->cell, NULL, (const NNSG2dFVec2 *)pos, 0, 0);
    NNS_G2dTickCellAnimation(anim, c);
    for (i = 0; i < count; i++) {
        attr[i].attr2 = (attr[i].attr2 & ~0xc00) | 0x400;
    }
    return count;
}

// subtask_redraw_text (0x0209cf68): Knife_Message_RedrawText with no argument list.
void subtask_redraw_text(s32 index) {
    Knife_Message_RedrawText(index, 0);
}

// subtask_setFlag (0x0209cf78): stores a byte in the subtask flag table.
void subtask_setFlag(u32 index, s8 value) {
    subtaskPlayerColors[index] = value;
}

// subtask_getFlag (0x0209cf88): reads a signed byte from the subtask flag table.
s8 subtask_getFlag(u32 index) {
    return (s8)subtaskPlayerColors[index];
}

// subtask_draw_player_status (0x0209cf98): draws the player's counters and item icons. buf1 is the BG character
// buffer, buf2 the palette buffer; index is the base row.
void subtask_draw_player_status(u8 *buf1, u8 *buf2, SUBTASK_PLAYER_WORK *pw, s32 index, u16 palette) {
    s32 keyRow;

    subtask_draw_total_ruppy(0x15, index + 6, pw->ruppyValue, buf1);
    set_bg_char_16_16(buf1, 0x13, index + 4, 3, 0x78);
    set_bg_char_8_8(buf1, 0x15, index + 5, 1, 0x55);
    subtask_draw_medal(0x16, index + 5, pw->medalValue, buf1);
    subtask_draw_daikaitengiri(8, index + 6, pw->daikaitengiri, buf1);
    subtask_draw_mastersword(0xa, index + 6, pw->mastersword, buf1);
    subtask_draw_kazenosinden(2, index + 5, pw->kazenosinden, buf1);
    subtask_draw_tokinoshinden(0xd, index + 6, pw->tokinoshinden, buf1);
    subtask_draw_shuurenjo(0xf, index + 6, pw->shuurenjo, buf1);
    keyRow = index + 4;
    subtask_draw_mori_key(0x1a, keyRow, pw->moriKey, buf1);
    subtask_draw_ice_key(0x1b, keyRow, pw->iceKey, buf1);
    subtask_draw_fire_key(0x1c, keyRow, pw->fireKey, buf1);
    set_bg_pal_xywh(buf2, 2, index + 4, 0x1c, 4, palette);
}

// subtask_draw_status_wallpaper (0x0209d128): draws the panels of the connected players over the wall paper and returns
// how many there are. A new panel slides in from the right. drawMode 2 also draws the link markers.
s32 subtask_draw_status_wallpaper(s32 layoutMode, s32 drawMode) {
    SubtaskStatusSlot *slot;
    BOOL solo;
    s32 y;
    u8 *paletteBuffer;
    s32 offset;
    s32 j;
    s32 charNo;
    s32 i;
    s32 row;
    s32 count;
    s32 x;
    s32 linkedCount;
    SubtaskStatusSprite *sprite;

    linkedCount = 0;
    screenResources.work->bgBuffer = (u8 *)screenResources.bg[1].info.scrChunk->rawData;
    paletteBuffer = (u8 *)screenResources.bg[2].info.scrChunk;
    solo = FALSE;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        solo = TRUE;
    }
    for (i = 0; i < 4; i++) {
        slot = &screenResources.slots[i];
        SUBTASK_PLAYER_WORK &status = screenResources.work->status[i];
        sprite = &screenResources.sprites[slot->spriteIndex];
        GetSubtaskPlayerStatus(i, &status);
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (i > 0) {
                status.linkOk = 0;
            }
        }
        if (status.linkOk == 0) {
            if (screenResources.linkShown[i + 1] == 0) {
                screenResources.slideX[i] = 0xf0;
            }
            row = i * 4;
            screenResources.linkShown[i] = status.linkOk;
            set_bg_NULL_xywh(screenResources.work->bgBuffer, 2, row + 4, 0x1c, 4);
            set_bg_NULL_xywh(paletteBuffer + 0xc, 2, row + 4, 0x1c, 4);
            continue;
        }
        slot->spriteIndex = status.playerColor;
        linkedCount++;
        offset = i * 4;
        if (screenResources.linkShown[i] == 0) {
            subtask_redraw_text(i);
        }
        screenResources.linkShown[i] = status.linkOk;
        {
            s32 countdown = screenResources.slideX[i];
            if (countdown > 0) {
                if (countdown > 0x40) {
                    screenResources.slideX[i] = countdown - 8;
                } else if (countdown > 0x20) {
                    screenResources.slideX[i] = countdown - 4;
                } else if (countdown > 0x10) {
                    screenResources.slideX[i] = countdown - 2;
                } else if (countdown > 0) {
                    screenResources.slideX[i] = countdown - 1;
                }
            }
        }
        if (layoutMode == 0 && status.linkOk != 0) {
            if (solo) {
                subtask_draw_player_status(screenResources.work->bgBuffer,
                                           (u8 *)screenResources.bg[2].info.scrChunk->rawData, &status, offset, 3);
            } else {
                subtask_draw_player_status(screenResources.work->bgBuffer,
                                           (u8 *)screenResources.bg[2].info.scrChunk->rawData, &status, offset,
                                           (u16)(status.playerColor + 5));
            }
        }
        if (status.isLocal != 0) {
            slot->frameCount++;
            if (slot->frameCount % 30 == 0) {
                slot->blinkStep++;
            }
            if ((slot->blinkStep & 1) == 0) {
                x = screenResources.slideX[i] + (slot->x >> 12) - 12;
                y = slot->y >> 12;
                charNo = sprite->baseChar + 7;
                if (layoutMode != 0 && i != 0) {
                    x += 0x20;
                } else if (drawMode != 2) {
                    x -= 2;
                    y -= 6;
                    if (i > 0) {
                        charNo = 0xb;
                    }
                }
                count = subtask_draw_oam_you(x, y, charNo, screenResources.work->oam);
                PushOam(screenResources.work, count);
            }
        }
        if (!solo) {
            s32 y = i * 0x20 + 0x21;
            s32 x = screenResources.slideX[i];
            s32 tile = i * 2 + 0x104;
            charNo = sprite->baseChar + 7;
            if (drawMode != 2 && i > 0) {
                charNo = 0xb;
            }
            s32 count = subtask_draw_oam(x + 0x11, y, tile, charNo, (GXOamShape)0x4000, screenResources.work->oam);
            PushOam(screenResources.work, count);
        }
        if (drawMode == 2) {
            s32 slide = screenResources.slideX[i];
            s32 linkX = slot->x;
            s32 linkY = slot->y;
            if (solo) {
                slide -= 6;
            }
            s32 count = subtask_draw_oam_link(linkX + (slide << 12), linkY, sprite->anim, screenResources.work->oam, 0);
            PushOam(screenResources.work, count);
            if (solo) {
                SubtaskStatusSlot *other = &screenResources.slots[1];

                GetSubtaskPlayerStatus(1, &status);
                other->spriteIndex = status.playerColor;
                count = subtask_draw_oam_link(slot->x + 0xa000, 0x30000,
                                              screenResources.sprites[other->spriteIndex].anim,
                                              screenResources.work->oam, 0);
                PushOam(screenResources.work, count);
            }
        }
    }
    if (drawMode == 2) {
        for (j = 0; j < 4; j++) {
            sprite = &screenResources.sprites[j];
            NNS_G2dTickCellAnimation(sprite->anim, sprite->animStep);
        }
    }
    DC_FlushRange(screenResources.work->bgBuffer, 0x600);
    subTaskSendScr(1, screenResources.work->bgBuffer, 0, 0x600);
    DC_FlushRange(paletteBuffer + 0xc, 0x600);
    subTaskSendScr(2, paletteBuffer + 0xc, 0, 0x600);
    return linkedCount;
}

// The texts of the wall paper screen: 9x2 cells on BG 1 of the sub screen
static const Knife::Message::RenderTargetDesc lobbyTextTargets[] = {
    // text id, kind, area, first character, x, y, width, height, palette, position in pixels, -, -, -
    {0x844, 11, NULL, 800, 8, 4, 9, 2, 0, 0, 3, 0, 0, 0},
    {0x845, 11, NULL, 818, 8, 8, 9, 2, 0, 0, 3, 0, 0, 0},
    {0x846, 11, NULL, 836, 8, 12, 9, 2, 0, 0, 3, 0, 0, 0},
    {0x847, 11, NULL, 854, 8, 16, 9, 2, 0, 0, 3, 0, 0, 0},
};

Knife::Message::TextRenderSceneInfo lobbyTextSceneInfo = {
    0x400,
    {1, 1, 1, 1, 1, 1, 1, 1},  // BG palettes, main screen
    {1, 1, 1, 1, 1, 1, 1, 1},  // OBJ palettes, main screen
    {15, 1, 1, 1, 1, 1, 1, 1}, // BG palettes, sub screen
    {1, 1, 1, 1, 1, 1, 1, 1},  // OBJ palettes, sub screen
    {NULL}, {NULL},            // BG and OBJ screen buffers
    NULL, NULL,                // OAM buffers
    {{{0}}}, 0, 0,             // pictograms, main screen
    {{{0}}}, 0, 0,             // pictograms, sub screen
    {0}, 0, 0,                 // renderer arguments, character and line spacing
    4, lobbyTextTargets,
};

// subTask_free_slot (0x0209d690): frees the two pointer slots of entry index (each slot is a pointer and a size word)
void subTask_free_slot(s32 index) {
    u32 *slot = (u32 *)&screenResources.bg[index];

    if (slot[0] != 0) {
        GlobalFree((void *)slot[0]);
        slot[0] = 0;
        slot[1] = 0;
    }
    if (slot[2] != 0) {
        GlobalFree((void *)slot[2]);
        slot[2] = 0;
        slot[3] = 0;
    }
    if (slot[4] != 0) {
        GlobalFree((void *)slot[4]);
        slot[4] = 0;
        slot[5] = 0;
    }
    if (slot[6] != 0) {
        GlobalFree((void *)slot[6]);
        slot[6] = 0;
        slot[7] = 0;
    }
}

// Frees the palette, character, cell and animation buffers of an OBJInfo that are allocated.
void subTask_free_objinfo(OBJInfo *info) {
    if (info->palBuf != 0) {
        GlobalFree(info->palBuf);
        info->palBuf = 0;
    }
    if (info->charBuf != 0) {
        GlobalFree(info->charBuf);
        info->charBuf = 0;
    }
    if (info->langCharBuf != 0) {
        GlobalFree(info->langCharBuf);
        info->langCharBuf = 0;
    }
    if (info->cellBuf != 0) {
        GlobalFree(info->cellBuf);
        info->cellBuf = 0;
        info->cellBank = 0;
    }
    if (info->animBuf != 0) {
        GlobalFree(info->animBuf);
        info->animBuf = 0;
    }
}

static inline void SetSlotPos(SubtaskStatusSlot *slot, s32 x, s32 y) {
    slot->x = x << 12;
    slot->y = y << 12;
}

static inline void ClearPhase(SubtaskStatusWork *&work) {
    work->indicatorCountdown = 0;
    work->indicatorCountdownAlt = 0;
}

// subTask_wall_paper_init (0x0209d78c): sets up the wall paper screen: the background and object resources, the four
// player panels with their link markers, the text renderer and the fade in
void subTask_wall_paper_init(void) {
    ClearPhase(screenResources.work);
    subTask_init_vram(0);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1010;
    screenResources.slideX[0] = 0;
    screenResources.slideX[1] = 0;
    screenResources.slideX[2] = 0;
    screenResources.slideX[3] = 0;
    screenResources.gameStartChoice = 0;
    screenResources.unk_2f68 = -1;
    screenResources.unk_2f6c = 0;
    screenResources.unk_2f70 = 0;
    subTask_init_bg3(0x2c, -1, 0x2d);
    subTask_init_bg2(0x12, 0x13, 0x14);
    subTask_init_bg2_lang(0, 0x2000);

    BGInfo *bg = &screenResources.bg[1].info;
    bg->scrBuf = (u8 *)subtaskDataTable + _get_subtask_data(0x15);
    s32 size = _get_subtask_data_size(0x15);
    void *buffer = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(bg->scrBuf, buffer, size);
    bg->scrBuf = buffer;
    NNS_G2dGetUnpackedScreenData(buffer, &bg->scrChunk);
    DC_FlushRange((u8 *)bg->scrChunk->rawData, bg->scrChunk->szByte);
    subTaskSendScr(1, (u8 *)bg->scrChunk->rawData, 0, bg->scrChunk->szByte);
    subTask_setupBuffer(0);
    subTask_init_obj(0x17, 0x1a, 0x1b, 0x1c);
    subTask_init_obj_lang(1, 0x2000);

    OBJInfo *cellInfo = &screenResources.objInfo;
    for (s32 i = 0; i < 4; i++) {
        SubtaskStatusSprite *sprite = &screenResources.sprites[i];
        SubtaskStatusSlot *slot = &screenResources.slots[i];
        SetSlotPos(slot, 0x2c, i * 0x20 + 0x30);
        sprite->baseChar = i;
        sprite->animStep = 0x1000;
        sprite->anim = subTask_GetNewCellAnimation((s32 *)&sprite->cellAnimIndex);
        NNS_G2dInitCellAnimation(sprite->anim, NNS_G2dGetAnimSequenceByIdx(cellInfo->animBank, sprite->baseChar),
                        cellInfo->cellBank);
    }

    s32 language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    lobbyTextSceneInfo.objBuffers[1] = screenResources.bg[1].info.scrChunk->rawData;
    Knife::Message::SetupTextRenderer(&lobbyTextSceneInfo,
                                      (Knife::Message::Language)language, NULL);
    Knife_Message_setPendingPtr(0x100);
    KnifeApp *app = KnifeApp_getInstance();
    app->wirelessIcon.x = 0;
    app->wirelessIcon.y = 0;
    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1e00;
    eff_fade_in_init(0x1000);
}

// Ends the wall paper sub task: frees the slots, OBJ data and text renderer and stops sending; fades out unless the
// lobby leaves for its next screen 2.
void subTask_wall_paper_end(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
    }
    ClearCellDrawn();
    subTask_free_objinfo(&screenObjInfo);
    Knife_Message_CleanupTextRenderer();
    subTaskSendStop();
    if (screenFlags.lobbyResult == 1 && (s8)screenFlags.lobbyNextScreen == 2) {
        return;
    }
    eff_fade_out_init(0x1000);
}

// subTask_wallpaper_request (0x0209da28): bumps the frame counter of the work block
// and redraws the status wallpaper with mode 2.
void subTask_wallpaper_request(void) {
    screenFlags.work->frameCount += 1;
    subtask_draw_status_wallpaper(0, 2);
}

// subTaskSendStopScr (0x0209da54): clears the single request of index.
void subTaskSendStopScr(s16 index) {
    ScreenTransfer *entry = &screenResources.bgScreen[index];
    entry->size = 0;
    entry->offset = 0;
    entry->src = 0;
}

// subTaskSendScr (0x0209da7c): sets the single request of index.
void subTaskSendScr(s16 index, void *data, u32 offset, u32 size) {
    ScreenTransfer *entry = &screenResources.bgScreen[index];
    entry->size = size;
    entry->offset = offset;
    entry->src = data;
}

extern "C" volatile u32 data_0217d250[];
extern "C" volatile ScreenTransfer data_0217d260[][3];
extern "C" volatile u32 data_0217d2f0;
extern "C" volatile ScreenTransfer data_0217d2f4[];
extern "C" volatile u32 data_0217d1e8;
extern "C" volatile ScreenTransfer data_0217d1ec[];
extern "C" volatile u32 data_0217d21c;
extern "C" volatile ScreenTransfer data_0217d220[];

// Queues a character data transfer to sub BG index for the next VBlank (at most 3 per BG).
void subTaskSendBgChar(s16 index, void *data, u32 offset, u32 size) {
    volatile ScreenTransfer *entry;
    u32 count = data_0217d250[index];

    if (count <= 2) {
        entry = &data_0217d260[index][count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        data_0217d250[index] = data_0217d250[index] + 1;
    }
}

// Queues an OBJ character data transfer for the next VBlank (at most 2).
void subTaskSendObjChar(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d2f0;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 1) {
        entry = &data_0217d2f4[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// Queues a BG palette transfer for the next VBlank (at most 4).
void subTaskSendBgPlt(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d1e8;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 3) {
        entry = &data_0217d1ec[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// Queues an OBJ palette transfer for the next VBlank (at most 4).
void subTaskSendObjPlt(void *data, u32 offset, u32 size) {
    volatile u32 *counter = &data_0217d21c;
    u32 count = *counter;
    volatile ScreenTransfer *entry;

    if (count <= 3) {
        entry = &data_0217d220[count];
        entry->size = size;
        entry->offset = offset;
        entry->src = data;
        *counter = *counter + 1;
    }
}

// subTaskSendStop (0x0209dbc8): clears the transfer queues and the two status words.
void subTaskSendStop(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        *(u32 *)(((u8 *)&screenResources) + i * 12 + 0x2f7c) = 0;
        *(u32 *)(((u8 *)&screenResources) + i * 4 + 0x3014) = 0;
    }
    screenResources.bgPaletteCount = 0;
    screenResources.objPaletteCount = 0;
    screenFlags.objCharCount = 0;
}

// Sets the scroll of a sub-screen background, as G2S_SetBGnOffset does
static inline void SubBg_setOffset(volatile u32 *reg, s32 x, s32 y) {
    *reg = (u32)((x & 0x1ff) | ((y << 16) & 0x01ff0000));
}

// subTaskSetBG0Offset_reset: scrolls sub BG0 back to the origin
void subTaskSetBG0Offset_reset(void) {
    s32 *x = &screenResources.panelPos[0].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[0].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001010, *x, *y);
}

// subTaskSetBG1Offset_reset: scrolls sub BG1 back to the origin
void subTaskSetBG1Offset_reset(void) {
    s32 *x = &screenResources.panelPos[1].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[1].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001014, *x, *y);
}

// subTaskSetBG2Offset_reset: scrolls sub BG2 back to the origin
void subTaskSetBG2Offset_reset(void) {
    s32 *x = &screenResources.panelPos[2].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[2].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x04001018, *x, *y);
}

// subTaskSetBG3Offset_reset: scrolls sub BG3 back to the origin
void subTaskSetBG3Offset_reset(void) {
    s32 *x = &screenResources.panelPos[3].x;
    *x = 0;
    s32 *y = &screenResources.panelPos[3].y;
    *y = 0;
    SubBg_setOffset((volatile u32 *)0x0400101c, *x, *y);
}

extern u32 subtaskClearScreenReady;
extern u8 subtaskClearScreen[];

// subTask_setupBuffer (0x0209dd44): clears the 2 KB buffer once, flushes it and runs the variant for mode.
void subTask_setupBuffer(u32 mode) {
    if (subtaskClearScreenReady == 0) {
        MIi_CpuClearFast(0, subtaskClearScreen, 0x800);
        subtaskClearScreenReady = 1;
    }
    DC_FlushRange(subtaskClearScreen, 0x800);
    switch (mode) {
    case 0:
        GXS_LoadBG0Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 1:
        GXS_LoadBG1Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 2:
        GXS_LoadBG2Scr(subtaskClearScreen, 0, 0x800);
        break;
    case 3:
        GXS_LoadBG3Scr(subtaskClearScreen, 0, 0x800);
        break;
    }
}

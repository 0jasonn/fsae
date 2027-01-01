#include "engine/functions.h"
#include "engine/radar_init.h"
#include "global.h"
#include "game/radar_api.h"
#include "game/setbg.h"
#include "engine/cell_to_oams.h"
#include "engine/com_work.h"
#include "knife/subtask/subtask_radar_api.h"
#include "engine/oam_ring.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_work.h"
#include "engine/screen_globals.h"

// Radar screen (module radar): the stage, area and time readouts, the gauges and the player and goal markers.

// Character numbers of the stage and area readouts, indexed by the mode
static u16 radarStageChars[] = {0x90, 0xd0, 0xc0, 0x110, 0x100, 0x150, 0x140};
static u16 radarAreaChars[] = {0x40, 0x44, 0x48, 0x4c, 0x50, 0x54, 0x58, 0x5c, 0x80, 0x84, 0x88, 0x8c};

// Draws the stage readout for mode into buf (radarStageChars, 0x10 by 2 cells).
void draw_radar_stage(s32 mode, void *buf) {
    set_bg_char_xywh((u8 *)buf, 6, 0x15, 0x10, 2, 4, radarStageChars[mode]);
}

// Draws the area readout for mode into buf (radarAreaChars, 4 by 2 cells).
void draw_radar_area(s32 mode, void *buf) {
    set_bg_char_xywh((u8 *)buf, 0x16, 0x15, 4, 2, 4, radarAreaChars[mode]);
}

// draw_radar_time(long, void*) (0x020a650c): the time readout on row 0x15, minutes capped at 99 then seconds, as two digit
// cells each (tile 8 + digit), with the separator tile 7 between them
void draw_radar_time(s32 time, void *buf) {
    s32 minutes;
    s32 seconds;
    u16 digit;

    minutes = time / 60;
    seconds = time % 60;
    if (minutes > 99) {
        minutes = 99;
    }
    digit = minutes / 10 + 8;
    set_bg_char_8_16((u8 *)buf, 0x1a, 0x15, 3, digit);
    digit = minutes % 10 + 8;
    set_bg_char_8_16((u8 *)buf, 0x1b, 0x15, 3, digit);
    set_bg_char_8_16((u8 *)buf, 0x1c, 0x15, 3, 7);
    digit = seconds / 10 + 8;
    set_bg_char_8_16((u8 *)buf, 0x1d, 0x15, 3, digit);
    digit = seconds % 10 + 8;
    set_bg_char_8_16((u8 *)buf, 0x1e, 0x15, 3, digit);
}

// draw_radar_power(long, void*) (0x020a6658): power gauge cells (mode 1 draws the left cell only, mode 2 both)
void draw_radar_power(s32 mode, void *buf) {
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 2, 6, 0, 0x180);
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 4, 6, 0, 0x180);
    if (mode != 1) {
        if (mode != 2) {
            return;
        }
        set_bg_char_16_16((u8 *)buf, 4, 6, 0, 1);
    }
    set_bg_char_16_16((u8 *)buf, 2, 6, 0, 1);
}

// draw_radar_defense(long, void*) (0x020a66f0): defense gauge cells, same shape as the power gauge on row 11
void draw_radar_defense(s32 mode, void *buf) {
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 2, 0xb, 0, 0x180);
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 4, 0xb, 0, 0x180);
    if (mode != 1) {
        if (mode != 2) {
            return;
        }
        set_bg_char_16_16((u8 *)buf, 4, 0xb, 1, 3);
    }
    set_bg_char_16_16((u8 *)buf, 2, 0xb, 1, 3);
}

// draw_radar_speed(long, void*) (0x020a6788): speed gauge cells on row 16
void draw_radar_speed(s32 mode, void *buf) {
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 2, 0x10, 0, 0x180);
    set_bg_NULL_16_16_pal_chr((u8 *)buf, 4, 0x10, 0, 0x180);
    if (mode != 1) {
        if (mode != 2) {
            return;
        }
        set_bg_char_16_16((u8 *)buf, 4, 0x10, 2, 5);
    }
    set_bg_char_16_16((u8 *)buf, 2, 0x10, 2, 5);
}

// draw_radar_kakera(long, void*) (0x020a6830): the kakera gauge on column 0x1b, four base blocks of height 3 and then, for
// each level from 1 to mode, a pair of blocks (height 2 and 1); the switch falls through from the highest level down
void draw_radar_kakera(s32 mode, void *buf) {
    set_bg_char_xywh((u8 *)buf, 0x1b, 4, 2, 3, 0, 0x180);
    set_bg_char_xywh((u8 *)buf, 0x1b, 8, 2, 3, 0, 0x180);
    set_bg_char_xywh((u8 *)buf, 0x1b, 0xc, 2, 3, 0, 0x180);
    set_bg_char_xywh((u8 *)buf, 0x1b, 0x10, 2, 3, 0, 0x180);
    switch (mode) {
    case 0:
        break;
    case 4:
        set_bg_char_xywh((u8 *)buf, 0x1b, 0x10, 2, 2, 0, 0x12);
        set_bg_char_xywh((u8 *)buf, 0x1b, 0x12, 2, 1, 0, 0x14);
    case 3:
        set_bg_char_xywh((u8 *)buf, 0x1b, 0xc, 2, 2, 0, 0x12);
        set_bg_char_xywh((u8 *)buf, 0x1b, 0xe, 2, 1, 0, 0x14);
    case 2:
        set_bg_char_xywh((u8 *)buf, 0x1b, 8, 2, 2, 0, 0x12);
        set_bg_char_xywh((u8 *)buf, 0x1b, 0xa, 2, 1, 0, 0x14);
    case 1:
        set_bg_char_xywh((u8 *)buf, 0x1b, 4, 2, 2, 0, 0x12);
        set_bg_char_xywh((u8 *)buf, 0x1b, 6, 2, 1, 0, 0x14);
        break;
    }
}

// Work block at subTaskWork (the subtask screen work): the radar OAM buffer at +0x3e0 and its entry count at +0x460.
typedef struct RadarWork {
    u8 unk_000[0x3e0];
    u8 oamBuf[0x80];   // 0x3e0: attribute entries written by subtask_draw_oam
    s32 oamCount;      // 0x460: number of entries written so far
} RadarWork;

// Width and height of a sprite shape in pixels
static inline u32 ObjW(GXOamShape shape) { return objWidthTable[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30]; }
static inline u32 ObjH(GXOamShape shape) { return objHeightTable[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30]; }
static inline void GetSize(GXOamShape shape, u16 &width, u16 &height) {
    width = ObjW(shape);
    height = ObjH(shape);
}
static inline void PushOam(RadarWork **work, s32 count) {
    OamRing_Push((OamRing *)&screenResources, (const OamRecord *)((*work)->oamBuf), (u16)count);
    (*work)->oamCount += count;
}
// Coordinate of the edge of a sprite centred on center
static inline s32 Centered(s32 center, s32 size) { return center - size / 2; }

// draw_radar_player_pos(long, long, long, long, bool) (0x020a6a50): the marker of one player on the radar map at
// (x + 0x38, y + 0x10): the call ring while slot >= 0, the marker itself and the label above it
void draw_radar_player_pos(s32 player, s32 x, s32 y, s32 slot, bool isLocal) {
    s32 palette;
    u16 height;
    u32 color;
    s32 charNo;
    GXOamShape shape;
    u16 width;
    s32 labelWidth;
    s32 labelHeight;
    s32 count;
    RadarWork **work;
    RadarWork **ringWork;
    ComPacket *rec;

    rec = &comWork.recv[player];
    color = rec->bits.playerColor;
    if (slot >= 0) {
        ringWork = (RadarWork **)&subTaskWork;
        shape = (GXOamShape)0x80000000;
        GetSize(shape, width, height);
        count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), (slot / 6 % 4) * 4 + 0x40, 1, shape, (GXOamAttr *)((*ringWork)->oamBuf));
        PushOam(ringWork, count);
    }
    work = (RadarWork **)&subTaskWork;
    {
        shape = (GXOamShape)0;
        GetSize(shape, width, height);
        count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), radarDrawState[1] / 8 + 0x20, color + 7, shape, (GXOamAttr *)((*work)->oamBuf));
        PushOam(work, count);
    }
    if (isLocal) {
        charNo = 0x23;
        palette = 0;
        shape = (GXOamShape)0;
        labelWidth = ObjW(shape);
        labelHeight = ObjH(shape);
    } else {
        charNo = player * 2;
        palette = color + 7;
        shape = (GXOamShape)0x4000;
        labelWidth = ObjW(shape);
        labelHeight = ObjH(shape);
    }
    count = subtask_draw_oam(x + 0x38 - labelWidth / 2, Centered(y + 0x10, labelHeight) - 8, charNo, palette, shape, (GXOamAttr *)((*work)->oamBuf));
    PushOam(work, count);
}

// draw_radar_goal_pos(long, long) (0x020a6cc0): the goal marker, one OAM entry centred on (x + 0x38, y + 0x10)
void draw_radar_goal_pos(s32 x, s32 y) {
    GXOamShape shape = (GXOamShape)0;
    u16 width;
    u16 height;
    s32 count;

    width = objWidthTable[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30];
    height = objHeightTable[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30];
    count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), 0x24, shape, shape,
                             subTaskWork->oam);
    OamRing_Push((OamRing *)&screenResources, (const OamRecord *)subTaskWork->oam, (u16)count);
    subTaskWork->oamCount += count;
}

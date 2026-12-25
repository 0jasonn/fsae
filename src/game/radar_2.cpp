#include "engine/functions.h"
#include "engine/com_work.h"
#include "knife/subtask/subtask_radar_api.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "game/radar_api.h"
#include "knife/subtask/subtask_work.h"
#include "engine/screen_globals.h"

// Functions in this file (plain names from the debug build, C linkage):
//   draw_radar_player_pos (0x020a6a50), draw_radar_goal_pos (0x020a6cc0)

// Work block at data_0217d348 (the subtask screen work): the radar OAM buffer at +0x3e0 and its entry count at +0x460.
typedef struct RadarWork {
    u8 unk_000[0x3e0];
    u8 oamBuf[0x80];   // 0x3e0: attribute entries written by subtask_draw_oam
    s32 oamCount;      // 0x460: number of entries written so far
} RadarWork;

extern const u16 data_020df054[][4];   // sprite widths, [size][shape]
extern const u16 data_020df03c[][4];   // sprite heights, [size][shape]

// Width and height of a sprite shape in pixels
static inline u32 ObjW(GXOamShape shape) { return data_020df054[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30]; }
static inline u32 ObjH(GXOamShape shape) { return data_020df03c[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30]; }
static inline void GetSize(GXOamShape shape, u16 &width, u16 &height) {
    width = ObjW(shape);
    height = ObjH(shape);
}
static inline void PushOam(RadarWork **work, s32 count) {
    OamRing_Push((OamRing *)&data_0217a23c, (const OamRecord *)((*work)->oamBuf), (u16)count);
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
    color = rec->bits.b0;
    if (slot >= 0) {
        ringWork = (RadarWork **)&data_0217d348;
        shape = (GXOamShape)0x80000000;
        GetSize(shape, width, height);
        count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), (slot / 6 % 4) * 4 + 0x40, 1, shape, (GXOamAttr *)((*ringWork)->oamBuf));
        PushOam(ringWork, count);
    }
    work = (RadarWork **)&data_0217d348;
    {
        shape = (GXOamShape)0;
        GetSize(shape, width, height);
        count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), data_0217e2cc[1] / 8 + 0x20, color + 7, shape, (GXOamAttr *)((*work)->oamBuf));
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

    width = data_020df054[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30];
    height = data_020df03c[(shape & 0xc000) >> 14][(shape & 0xc0000000) >> 30];
    count = subtask_draw_oam(x + 0x38 - ((u32)width >> 1), y + 0x10 - ((u32)height >> 1), 0x24, shape, shape,
                             (GXOamAttr *)(data_0217d348 + 0x3e0));
    OamRing_Push((OamRing *)&data_0217a23c, (const OamRecord *)(data_0217d348 + 0x3e0), (u16)count);
    ((RadarWork *)data_0217d348)->oamCount += count;
}

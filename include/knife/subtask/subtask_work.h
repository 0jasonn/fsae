#ifndef KNIFE_SUBTASK_SUBTASK_WORK_H
#define KNIFE_SUBTASK_SUBTASK_WORK_H

#include "engine/functions.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "engine/subtask_status.h"
#include "sdk/gx/gx_oam.h"
#include "sdk/gx/vram_bank_bits_api.h"

// Functions and work blocks the implementer A subtask files share (original C names where the symbols are plain).

// Work area used while drawing the status screen.
typedef struct SubtaskStatusWork {
    u8 unk_00[0x3e0];
    GXOamAttr oam[16];             // 0x3e0
    s32 oamCount;                  // 0x460
    SUBTASK_PLAYER_WORK status[4]; // 0x464
    u8 unk_4b4[0x51c - 0x4b4];
    s32 indicatorCountdown;        // 0x51c
    s32 indicatorCountdownAlt;     // 0x520
    u8 unk_524[0x52c - 0x524];
    u32 frameCount;                // 0x52c: frames since the screen came up
    u8 unk_530[0x934 - 0x530];
    u8 *bgBuffer;                  // 0x934: screen data the status panels are written to
    u8 hexText[4];                 // 0x938: number text written by subtask_hex_ascii_work, length not known
} SubtaskStatusWork;

// Work block of the current subtask screen. Some subtasks (radar, raster, push start, mode select, ...) use the part from
// 0x4b4 on in their own way: they cast it to their own work struct.
extern SubtaskStatusWork *subTaskWork;

// Work block of the subtask screens (pointer at subTaskWork); only the fields used by these files are named.
typedef struct SubtaskPushStartWork {
    u8 unk_00[0x51c];
    s32 phase;         // 0x51c: 0 while waiting for a press, then 1 and up
    u8 unk_520[0xc];
    u32 frameCount;    // 0x52c
    s32 blinkCount;    // 0x530
} SubtaskPushStartWork;

// Hex text helpers of the subtask screens (0x0209ae98 integrated in src/knife/subtask/subtask_work_hex.cpp; the tile mapping in
// src/knife/subtask/subtask_char_tile.cpp). subtask_hex_ascii_work returns the digit count written by hex_ascii_chg0.
extern "C" s32 subtask_hex_ascii_work(s32 a, s32 b, u32 c);

#endif

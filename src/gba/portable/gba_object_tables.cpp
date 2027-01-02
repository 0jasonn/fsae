#include "engine/anim_tables.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "game/pl_gfx_frames.h"

// Tables of src/gba/gba_object.s that are shared or large, for the portable build. The small ones are in the files that use them. The
// bytes are those of the original.

// The original has the address of gfxSetTable here. It is no animation table, an object with this spriteIndex must not be animated.
#define GFX_SET_TABLE ((const u8 *const *)gfxSetTable)

// Animation table of every spriteIndex
extern const u8 *const *const animTables[] = {
    /* 00 */ plAnimTable, plAnimTable, plAnimTable, em01_anims,
    /* 04 */ em02_anims, em03_anims, em04_anims, set00_animTable,
    /* 08 */ em05_anims, obj09_anims, warphole_anims, pot_anims,
    /* 0c */ set07_anims, set07_anims, set07_anims, set01_anims,
    /* 10 */ GFX_SET_TABLE, set0f_animTable, set0d_anims, set0f_animTable,
    /* 14 */ GFX_SET_TABLE, rader_anims, em06_anims, em07_anims,
    /* 18 */ set11_anims, set12_anims, set13_anims, set14_anims,
    /* 1c */ set15_anims, set16_anims, set0f_animTable, set0f_animTable,
    /* 20 */ set0f_animTable, set0f_animTable, set1a_anims, tama00_anims,
    /* 24 */ NULL, set00_animTable, set00_animTable, set0f_animTable,
    /* 28 */ set00_animTable, set00_animTable, set0f_animTable, em08_anims,
    /* 2c */ em09_anims, em0a_anims, set23_anims, em0b_anims,
    /* 30 */ tama01_anims, em0e_anims, set2a_anims, em0f_anims,
    /* 34 */ tama03_anims, set02_anims, em10_anims, set30_anims,
    /* 38 */ em00_anims, tama04_anims, set31_anims, em11_anims,
    /* 3c */ em12_anims, set33_anims, set33_anims, set33_anims,
    /* 40 */ set43_anims, set34_anims, set36_anims, set37_anims,
    /* 44 */ set38_anims, set39_anims, em13_anims, em14_anims,
    /* 48 */ em15_anims, tama05_anims1, tama05_anims0, tama05_anims2,
    /* 4c */ set0a_anims, set0f_animTable, option_anims, option_anims,
    /* 50 */ em17_anims, em19_anims, em1a_anims, set0f_animTable,
    /* 54 */ set0f_animTable, em1b_anims, NULL, set0f_animTable,
    /* 58 */ set3e_anims, set3f_anims, set40_anims, set41_anims,
    /* 5c */ set0f_animTable, em1c_anims, tama06_anims, set42_anims,
    /* 60 */ NULL, em1d_anims, NULL, set44_anims,
    /* 64 */ em1e_anims, em1f_anims, set45_anims, set4e_anims,
    /* 68 */ NULL, set3c_anims, set46_anims, set28_anims0,
    /* 6c */ em16_anims, tama07_anims, em20_anims, set48_anims,
    /* 70 */ set0f_animTable, set0f_animTable, set4a_anims, set32_anims,
    /* 74 */ em21_anims, set4b_anims, set4c_anims, em22_anims,
    /* 78 */ em23_anims, em24_anims, em25_anims, set0f_animTable,
    /* 7c */ set50_anims1, set2e_anims, em26_anims, set52_anims,
    /* 80 */ set53_anims, em2a_anims, em28_anims, set58_anims10,
    /* 84 */ set58_anims6, set58_anims2, set58_anims9, set58_anims1,
    /* 88 */ set58_anims8, set58_anims0, set58_anims5, set58_anims3,
    /* 8c */ set58_anims4, set59_anims, set28_anims2, set5d_anims0,
    /* 90 */ set5d_anims1, set0a_altAnims, set28_anims1, set0d_coinAnims,
    /* 94 */ em29_anims, set5f_anims0, set5f_anims1, tama0a_anims,
    /* 98 */ tama0b_anims, em2c_anims, gufu_anims, gufu_anims,
    /* 9c */ NULL, NULL, set0f_animTable, set02_anims,
    /* a0 */ em2e_anims, set0f_animTable, NULL, tama10_anims,
    /* a4 */ em30_anims, em2f_anims, set67_anims, tama11_anims,
    /* a8 */ set69_anims1, set68_anims, NULL, set69_anims0,
    /* ac */ em31_anims, set67_anims, set0f_animTable, set0f_animTable,
    /* b0 */ set50_anims0, set50_anims2, NULL, NULL,
    /* b4 */ NULL, set28_anims2, set58_anims7,
};

// Graphics that an animation with its own tiles loads: entry of the graphics archive (zeldaData) by row (gfxSetRowOffsets) and graphics
// set 0 to 3
const u32 gfxSetTable[] = {
    0x93,  0x94,  0x95,  0xa5, //
    0x280, 0x281, 0x282, 0xa5, //
    0x288, 0x289, 0x28a, 0xa5,
};

// Row of gfxSetTable, in bytes, by gameState.themeNo
const u8 gfxSetRowOffsets[] = {0x00, 0x10, 0x20, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// Tiles of each frame by graphics set: number of tiles, first tile
const u16 (*const gfxFrameTables[])[2] = {plGfxFrames0, plGfxFrames1, plGfxFrames2, set42_gfxFrames};

// The entity pointer of each player. Used by the assembly of set00; the C++ goes through playerWork.
extern Entity *const *const playerEntityPtrs[] = {
    &playerWork[0].entity,
    &playerWork[1].entity,
    &playerWork[2].entity,
    &playerWork[3].entity,
};

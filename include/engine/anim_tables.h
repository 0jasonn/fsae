#ifndef ENGINE_ANIM_TABLES_H
#define ENGINE_ANIM_TABLES_H

#include "engine/zelda_data.h"
#include "types.h"

// Animations of the objects and the graphics that belong to them (gba_object)

// One frame of an animation
typedef struct AnimRecord {
    /* 00 */ u8 frameIndex;
    /* 01 */ u8 duration;
    /* 02 */ u8 flip;
    /* 03 */ u8 frame; // bits for the code of the object; with bit 7 the record is followed by an s16: how far to go back from there
} AnimRecord;

typedef const u8 *const AnimTable[]; // animations by number
extern AnimTable em00_anims, em01_anims, em02_anims, em03_anims, em04_anims, em05_anims, em06_anims, em07_anims, em08_anims,
    em09_anims, em0a_anims, em0b_anims, em0e_anims, em0f_anims, em10_anims, em11_anims, em12_anims, em13_anims, em14_anims,
    em15_anims, em16_anims, em17_anims, em19_anims, em1a_anims, em1b_anims, em1c_anims, em1d_anims, em1e_anims, em1f_anims,
    em20_anims, em21_anims, em22_anims, em23_anims, em24_anims, em25_anims, em26_anims, em28_anims, em29_anims, em2a_anims,
    em2c_anims, em2e_anims, em2f_anims, em30_anims, em31_anims, gufu_anims, obj09_anims, option_anims, pot_anims,
    rader_anims, set00_animTable, set01_anims, set02_anims, set07_anims, set0a_altAnims, set0a_anims, set0d_anims,
    set0d_coinAnims, set0f_animTable, set11_anims, set12_anims, set13_anims, set14_anims, set15_anims, set16_anims, set1a_anims,
    set23_anims, set28_anims0, set28_anims1, set28_anims2, set2a_anims, set2e_anims, set30_anims, set31_anims, set32_anims,
    set33_anims, set34_anims, set36_anims, set37_anims, set38_anims, set39_anims, set3c_anims, set3e_anims, set3f_anims,
    set40_anims, set41_anims, set42_anims, set43_anims, set44_anims, set45_anims, set46_anims, set48_anims, set4a_anims,
    set4b_anims, set4c_anims, set4e_anims, set50_anims0, set50_anims1, set50_anims2, set52_anims, set53_anims, set58_anims0,
    set58_anims1, set58_anims10, set58_anims2, set58_anims3, set58_anims4, set58_anims5, set58_anims6, set58_anims7,
    set58_anims8, set58_anims9, set59_anims, set5d_anims0, set5d_anims1, set5f_anims0, set5f_anims1, set67_anims, set68_anims,
    set69_anims0, set69_anims1, tama00_anims, tama01_anims, tama03_anims, tama04_anims, tama05_anims0, tama05_anims1,
    tama05_anims2, tama06_anims, tama07_anims, tama0a_anims, tama0b_anims, tama10_anims, tama11_anims, warphole_anims;

extern const u8 *plAnimTable[]; // players. Not const, so that it stands behind the animations like in the original
extern const u8 *const *const animTables[]; // by spriteIndex

// Graphics of animations that load their tiles frame by frame (UpdateAnimationLoadGfx)
extern const u32 gfxSetTable[];                  // entry in zeldaData, by row and graphics set
extern const u8 gfxSetRowOffsets[];              // row in bytes, by gameState.themeNo
extern const u16 (*const gfxFrameTables[])[2];   // number of tiles and first tile of each frame, by graphics set
extern u16 set42_gfxFrames[][2];

#endif

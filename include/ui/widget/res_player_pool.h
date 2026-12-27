#ifndef UI_WIDGET_RES_PLAYER_POOL_H
#define UI_WIDGET_RES_PLAYER_POOL_H

#include "types.h"
#include "engine/res_anim.h"

// Players of one resource file and the OAM ring they draw into (0x3034 bytes, created by ResPlayerPool_create)
typedef struct ResPlayerPool {
    /* 0000 */ u32 menu;
    /* 0004 */ u32 cellFile;
    /* 0008 */ u32 animFile;
    /* 000c */ NNSG2dCellDataBank *cellBank;
    /* 0010 */ KnbaBankHeader *animBank;
    /* 0014 */ NNSG2dCellAnimation slots[0x80];
    /* 2c14 */ s32 count;
    /* 2c18 */ u8 oamRing[7][4]; // OAM ring: header, then the entries
    /* 2c34 */ u8 oam[0x400];
} ResPlayerPool;

// Starts entry w of the pool in the next free player slot; returns the slot index, or -1 (res_player_pool_add.cpp).
extern "C" s32 ResPlayerPool_add(void *owner, u16 w);
// Clears the pool and returns it (res_player_pool_init.cpp).
extern "C" void *ResPlayerPool_init(void *self);

#endif

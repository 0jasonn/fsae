#ifndef UI_WIDGET_RES_PLAYER_POOL_H
#define UI_WIDGET_RES_PLAYER_POOL_H

#include "types.h"

// Starts entry w of the pool in the next free player slot; returns the slot index, or -1 (res_player_pool_add.cpp).
extern "C" s32 ResPlayerPool_add(void *owner, u16 w);

#endif

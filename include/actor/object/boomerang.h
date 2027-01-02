#ifndef ACTOR_OBJECT_BOOMERANG_H
#define ACTOR_OBJECT_BOOMERANG_H

#include "engine/entity.h"

// The flying boomerang (gba/gba_screen.s and gba/gba_cell.s).

extern "C" {
void Boomerang(Entity *e); // thumb, object 2 of objDispatchTable
void boomerang_init(Entity *e);
void boomerang_wait(Entity *e);
void boomerang_move(Entity *e);
void boomerang_return(Entity *e);
void boomerang_hitCell(Entity *e);
extern const s8 boomerangProbeOffsets[8][2]; // x, y of the point in front for each of the 8 directions
extern const u16 boomerangHitSfx[];
extern u8 data_021166a4[]; // hitbox (obj09_anim.cpp)
}

#endif

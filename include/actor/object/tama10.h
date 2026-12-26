#ifndef ACTOR_OBJECT_TAMA10_H
#define ACTOR_OBJECT_TAMA10_H

#include "engine/functions.h"

extern const s16 trigTable[];      // sine table, the cosine is 0x40 entries later
extern const s16 tama10_bobHeights[4]; // z offsets of tama10_move, one per 8 frames

void tama10_init(Entity *e); // 0x0207fb38
void tama10_move(Entity *e); // 0x0207fc20

#endif

#ifndef ACTOR_ENEMY_BGOBJ_6_H
#define ACTOR_ENEMY_BGOBJ_6_H

// Bg object actor. bgobj_init and bgobj_move have plain names in the ROM (extern "C").
#include "engine/functions.h"

extern "C" void bgobj_init(Entity *e);
extern "C" void bgobj_move(Entity *e);

#endif

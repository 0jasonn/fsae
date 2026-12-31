#ifndef ACTOR_ENEMY_EM19_H
#define ACTOR_ENEMY_EM19_H

#include "engine/functions.h"


void UpdateAnimationFourFrames(Entity *e); // also declared in enemy/em16.h
extern "C" {
void Em19(Entity *e);
}

#endif

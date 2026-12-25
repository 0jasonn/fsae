#ifndef ACTOR_OBJECT_WANWAN_H
#define ACTOR_OBJECT_WANWAN_H

#include "engine/entity.h"

// Calls that are not in engine/functions.h yet (reviewer: move to functions.h).

// Wanwan (bow-wow chain actor) functions, 0x0208139c and 0x02081a8c.
void wanwan_init(Entity *e);
extern const s16 trigTable[];
s32 wanwan_rangeCk(Entity *a, Entity *b, s16 radius);

#endif

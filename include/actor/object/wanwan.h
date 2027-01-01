#ifndef ACTOR_OBJECT_WANWAN_H
#define ACTOR_OBJECT_WANWAN_H

#include "engine/entity.h"
#include "engine/sine_table.h"

// Wanwan (bow-wow chain actor) functions, 0x0208139c and 0x02081a8c.
void wanwan_init(Entity *e);
s32 wanwan_rangeCk(Entity *a, Entity *b, s16 radius);

#endif

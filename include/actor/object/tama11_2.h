#ifndef ACTOR_OBJECT_TAMA11_2_H
#define ACTOR_OBJECT_TAMA11_2_H

#include "engine/functions.h"

// State table of the Tama11 dispatcher, indexed by e->action (tama11_actions)
extern const EntityFunc tama11_actions[];
// hitbox of the tama11 actor (tama11_hitbox)
extern const u8 tama11_hitbox[];

void tama11_init(Entity *e); // 0x0207fe64

#endif

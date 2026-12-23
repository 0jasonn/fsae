#ifndef ACTOR_OBJECT_TAMA11_2_H
#define ACTOR_OBJECT_TAMA11_2_H

#include "engine/functions.h"

// State table of the Tama11 dispatcher, indexed by e->action (data_020dcfd4)
extern const EntityFunc data_020dcfd4[];
// hitbox of the tama11 actor (data_020dcfcc)
extern const u8 data_020dcfcc[];

void tama11_init(Entity *e); // 0x0207fe64

#endif

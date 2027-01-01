#ifndef ACTOR_OBJECT_SET44_H
#define ACTOR_OBJECT_SET44_H

#include "engine/functions.h"
#include "global.h"
#include "actor/object/nemoto_3.h"
#include "engine/player.h"
#include "actor/object/frontcheck.h" // cellDeltaTable

// Defined elsewhere, used by the Set44 family.
extern const u32 flagBits[];              // flagBits, indexed by playerCount - 1

void Set44(Entity *e);
void set44_init(Entity *e);
void set44_wait(Entity *e);
void set44_move(Entity *e);
void set44_reset(Entity *e);

#endif

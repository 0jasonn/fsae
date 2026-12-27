#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/effectset.h"

// Spawns the effect that belongs to e->type (effectset_effectTypes) at the position of e.
void effectset(Entity *e) {
    Entity *effect = GetSetWork(0xf, effectset_effectTypes[e->type], 0);
    if (effect != 0) {
        ObjPosCopy(e, effect);
    }
}

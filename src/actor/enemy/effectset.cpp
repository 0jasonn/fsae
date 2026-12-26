#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/effectset.h"

// Functions in this file: effectset (0x0203e7a0).

void effectset(Entity *e) {
    Entity *effect = GetSetWork(0xf, effectset_effectTypes[e->type], 0);
    if (effect != 0) {
        ObjPosCopy(e, effect);
    }
}

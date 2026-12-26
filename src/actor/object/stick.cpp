#include "engine/functions.h"
#include "global.h"
#include "actor/object/heart_lift.h"

// stick family (module stick), 0x0206c068 .. 0x0206c0b0.
// Address -> name: 0x0206c068 stick_init (stick_move, 0x0206c0b0, is parked in scratch/agentA/nonmatching)

void stick_init(Entity *e) {
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->y.HALF.HI -= 1;
    InitAnimationForceUpdate(e, e->parent->type + 8);
    UpdateSpriteForCollisionLayer(e);
}

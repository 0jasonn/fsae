#include "engine/functions.h"
#include "global.h"
#include "actor/object/heart_lift.h"

// Actor stick: the arm on a rotating bar, first action.

// Sets up the stick one pixel higher, with the animation for its bar's type.
void stick_init(Entity *e) {
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->y.HALF.HI -= 1;
    InitAnimationForceUpdate(e, e->parent->type + 8);
    UpdateSpriteForCollisionLayer(e);
}

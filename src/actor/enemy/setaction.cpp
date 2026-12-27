#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Shared helper of em19.

// Sets action 5 and animation 3 of the entity. (Provisional name.)
void setActionAnim3(Entity *e) {
    e->action = 5;
    e->animationState = 3;
    InitAnimationForceUpdate(e, 3);
}

#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"

// Sets animation baseAnim or baseAnim + 1 by the side the enemy moves to (right or left half of direction); straight up
// or down keeps the side it has.
void seqset(Entity *e, int baseAnim) {
    if ((e->animationState & 0xe) == baseAnim) {
        if ((e->direction & 0xf) == 0 || (e->animationState & 1) == (e->direction >> 4)) {
            return;
        }
        InitAnimationForceUpdate(e, e->animationState = baseAnim + (e->direction >> 4));
        return;
    }
    InitAnimationForceUpdate(e, e->animationState = baseAnim + (e->animationState & 1));
}

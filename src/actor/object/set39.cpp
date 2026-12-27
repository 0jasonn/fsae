#include "engine/functions.h"
#include "global.h"
#include "actor/object/set38.h"

// Actor set39: a short animation that removes itself after 7 frames.

extern const EntityFunc set39Table[]; // set39Table, indexed by action

// Runs the handler of the current action.
void Set39(Entity *e) {
    set39Table[e->action](e);
}

// Starts animation 0 in draw list 3 with a 7-frame timer.
void set39_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 3;
    e->action++;
    e->timer = 7;
    InitAnimationForceUpdate(e, 0);
}

// Animates and removes the actor when the timer ends.
void set39_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

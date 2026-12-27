#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"

// Actor set3f: a still picture (animation = type) drawn on its layer. The file also holds set04_typeDispatch.

extern const EntityFunc set3f_actions[]; // state table indexed by e->action
extern const EntityFunc set04_typeActions[]; // state table indexed by e->type

// Runs the handler of the current action.
void Set3f(Entity *e) {
    set3f_actions[e->action](e);
}

// Shows animation number type on the layer of the actor.
void set3f_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, e->type);
}

// Empty: there is nothing to do after the init.
void set3f_nop(Entity *e) {
}

// Runs the set04 handler for the type of the actor.
void set04_typeDispatch(Entity *e) {
    set04_typeActions[e->type](e);
}

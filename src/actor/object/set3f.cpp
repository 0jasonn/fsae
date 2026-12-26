#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"

// Set3f actor (module set3f). Address -> name:
//   0x0205dc90 Set3f (original name), 0x0205dcac set3f_init, 0x0205dcec set3f_nop (renamed from set3f_nop),
//   0x0205dcf0 set3f_typeDispatch (renamed from set3f_typeDispatch)

extern const EntityFunc set3f_actions[]; // state table indexed by e->action
extern const EntityFunc set3f_typeActions[]; // state table indexed by e->type

void Set3f(Entity *e) {
    set3f_actions[e->action](e);
}

void set3f_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, e->type);
}

void set3f_nop(Entity *e) {
}

void set3f_typeDispatch(Entity *e) {
    set3f_typeActions[e->type](e);
}

#include "engine/functions.h"
#include "global.h"
#include "actor/object/ed_fairy.h"

// Ending fairy actor (module ed_fairy). The fairy flutters with the states it shares with the opening fairy
// (op_fairy.cpp).

extern const EntityFunc ed_fairy_states[]; // state table indexed by e->action

// Ending fairy: runs the handler of the current action.
void ed_fairy(Entity *e) {
    ed_fairy_states[e->action](e);
}

// ed_fairy_init, 0x0205f7a8: ending fairy; places itself on the point of its type2, remembers it as the home
// position and starts with a random direction.
void ed_fairy_init(Entity *e) {
    e->action = 2;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.palette = e->type2 + 0xd;
    e->x.HALF.HI = ed_fairy_positions[e->type2 * 2];
    e->y.HALF.HI = ed_fairy_positions[e->type2 * 2 + 1];
    VARS(Vars_EdFairy, e)->homeX = e->x.HALF.HI;
    VARS(Vars_EdFairy, e)->homeY = e->y.HALF.HI;
    e->direction = Random() & 0x1f;
    e->speed = 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Empty: type 4 of set5a_typeActions has nothing to do.
void ed_fairy_NoOp(Entity *e) {
}

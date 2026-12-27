#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set26.h"

// Actor set26, an item actor: a handler per type2, each with its own table of actions, and the init of type 0.

// Dispatcher: runs the handler for the current type2.
void Set26(Entity *e) {
    set26_typeTable[e->type2](e);
}

// Dispatcher: runs the handler for the current action (type 0 items).
void set26_type0(Entity *e) {
    set26_type0Table[e->action](e);
}

// Dispatcher: runs the handler for the current action (type 1 items).
void set26_type1(Entity *e) {
    set26_type1Table[e->action](e);
}

// Init of a type 0 item: advances the action and sets the status, the pose and the hitbox.
void itemget_type0_init(Entity *e) {
    u8 action;

    action = e->action;
    e->action = action + 1;
    e->statusFlags = 0x89;
    e->hurtType = 0x38;
    e->hitType = 0x45;
    e->hitbox = itemget_type0_hitbox;
    e->collisionMask = 0xaa;
}

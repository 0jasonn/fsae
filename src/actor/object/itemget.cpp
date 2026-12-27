#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set26.h"

// Set26 (module itemget): setup of a type 1 object.

// Init of a type 1 item: advances the action and stores the type bits of the entity.
void itemget_type1_init(Entity *e) {
    u8 action;

    action = e->action;
    e->action = action + 1;
    VARS(Vars_Set26, e)->typeBits = ParseTypeBits(e->type);
}

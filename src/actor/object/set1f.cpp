#include "engine/functions.h"
#include "actor/object/set1f.h"
#include "global.h"

// Set object 0x1f (module set1f): a sprite that bobs up and down.

// Runs the handler of the current action.
void Set1f(Entity *e) {
    set1f_actions[e->action](e);
}

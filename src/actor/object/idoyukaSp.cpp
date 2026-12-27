#include "engine/functions.h"
#include "actor/object/idoyukaSp.h"
#include "global.h"

// idoyukaSp actor (module idoyukaSp): creates an object while the area flags hold all of its type bits.

// Runs the handler of the current action. (Provisional name.)
void idoyukaSp(Entity *e) {
    idoyukaSp_actions[e->action](e);
}

// Stores the type bits of type2 and goes on to the wait.
void idoyukaSp_init(Entity *e) {
    VIDOYUKA(e)->typeBits = ParseTypeBits(e->type2);
    e->action++;
}

// Waits until the area flags hold all type bits, then creates the object of entry timer of idoyukaSp_list.
void idoyukaSp_wait(Entity *e) {
    Entity *child;

    if ((VIDOYUKA(e)->typeBits & em12_typeMasks[e->areaIndex]) != VIDOYUKA(e)->typeBits) {
        return;
    }
    child = GetObjWork();
    if (child != NULL) {
        if (InitObjFromEntry(child, &idoyukaSp_list[e->timer * 4], e->areaIndex)) {
            child->areaIndex = e->areaIndex;
        }
    }
    e->action++;
}

// Waits until the flags no longer hold all type bits, then goes back to idoyukaSp_wait.
void idoyukaSp_wait2(Entity *e) {
    if (VIDOYUKA(e)->typeBits != (VIDOYUKA(e)->typeBits & em12_typeMasks[e->areaIndex])) {
        e->action--;
    }
}

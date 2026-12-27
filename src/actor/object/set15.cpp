#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Set object 0x15 (module set15): both of its states are empty.

extern const EntityFunc set15_stateTable[]; // indexed by e->action (was set15_stateTable)

// Runs the handler of the current action.
void Set15(Entity *e) {
    set15_stateTable[e->action](e);
}

// Empty state 0.
void set15_nop0(Entity *e) {
}

// Empty state 1.
void set15_nop1(Entity *e) {
}

#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Set object 0x15 (module set15): both of its states are empty.

void set15_nop0(Entity *e);
void set15_nop1(Entity *e);

static const EntityFunc set15_stateTable[] = {set15_nop0, set15_nop1}; // indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set15_anim0[] = {0, 255, 0, 0x80};
extern const u8 *const set15_anims[] = {set15_anim0};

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

#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/waitset.h"

// Shared helper of em19.

// The u16 at 0x70 is the wait counter; its meaning depends on the caller's Vars, so it is named here only.
typedef struct Vars_waitset {
    u8 unk_00[0x70];
    u16 waitTimer; // frames to wait, set to 0x3c
} Vars_waitset;

// Hides the enemy and starts a 60 frame wait (action 1).
void waitset(Entity *e) {
    e->action = 1;
    VARS(Vars_waitset, e)->waitTimer = 0x3c;
    e->spriteSettings.draw = 0;
}

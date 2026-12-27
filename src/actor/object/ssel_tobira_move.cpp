#include "engine/functions.h"
#include "global.h"
#include "actor/object/ssel_tobira_api.h"
#include "knife/app/knife_app.h"

// ssel_tobira_move.cpp: 0x0206f354 .. 0x0206f3e4, 2 functions. Address -> name:
//   0x0206f354 ssel_tobira_move, 0x0206f3e0 set47_nop

typedef struct SselTobiraCursorList {
    u32 cursor[3]; // cursor index of the stage select at which each door stays, indexed by type2
} SselTobiraCursorList;
extern const SselTobiraCursorList sselTobiraCursorList; // 0x020dae2c

// ssel_tobira_move, 0x0206f354. Counts the timer up and shows the door after 11 frames; the door is removed as soon
// as the stage select cursor (KnifeApp byte 0xcb0) leaves the stage it belongs to.
void ssel_tobira_move(Entity *e) {
    SselTobiraCursorList list = sselTobiraCursorList;
    e->spriteIndex = 0xb4;
    e->spriteSettings.palette = 0;
    e->timer++;
    if (e->timer >= 0xc) {
        e->spriteSettings.draw = 1;
    }
    UpdateAnimationSingleFrame(e);
    if (list.cursor[e->type2] != KnifeApp_getInstance()->stageCursor) {
        PutObjWork(e);
    }
}

// set47_nop (0x0206f3e0): bx lr stub, used as a function pointer by another module.

// The name set47_nop is provisional.
void set47_nop(void) {
}
